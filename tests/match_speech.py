"""Render real speech through the product presets and match playback loudness."""

import argparse
from array import array
from concurrent.futures import ProcessPoolExecutor
from functools import partial
import json
from math import isfinite, log10
from pathlib import Path
import subprocess
import sys
import wave


RATE = 48000
SHELF = (1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585)
HIGHPASS = (1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621)


def gain(db):
    return 10.0 ** (db / 20.0)


def dbfs(amplitude):
    return 20.0 * log10(max(amplitude, 1e-12))


def biquad(signal, coefficients):
    b0, b1, b2, a1, a2 = coefficients
    z1 = z2 = 0.0
    for sample in signal:
        output = b0 * sample + z1
        z1 = b1 * sample - a1 * output + z2
        z2 = b2 * sample - a2 * output
        yield output


def loudness(samples):
    step = RATE // 10
    power = 0.0
    blocks = []
    for index, sample in enumerate(biquad(biquad(samples, SHELF), HIGHPASS), 1):
        power += sample * sample
        if index % step == 0:
            blocks.append(power / step)
            power = 0.0
    energies = [sum(blocks[index:index + 4]) / 4.0 for index in range(len(blocks) - 3)]
    absolute = [value for value in energies if value > 10.0 ** ((-70.0 + 0.691) / 10.0)]
    if not absolute:
        raise ValueError("No full 400 ms blocks above the absolute gate")
    threshold = sum(absolute) / len(absolute) / 10.0
    relative = [value for value in absolute if value > threshold]
    return -0.691 + 10.0 * log10(sum(relative) / len(relative))


def read_wav(path):
    with wave.open(str(path), "rb") as source:
        if (source.getframerate(), source.getnchannels(), source.getsampwidth()) != (RATE, 1, 2):
            raise ValueError(f"{path} must be mono 48 kHz 16-bit PCM")
        samples = array("h", source.readframes(source.getnframes()))
    return array("f", (sample / 32768.0 for sample in samples))


def write_wav(path, samples):
    pcm = array("h", (min(32767, max(-32768, round(value * 32768.0))) for value in samples))
    with wave.open(str(path), "wb") as output:
        output.setparams((1, 2, RATE, 0, "NONE", "PCM"))
        output.writeframes(pcm.tobytes())


def read_floats(path):
    samples = array("f", path.read_bytes())
    if sys.byteorder != "little":
        samples.byteswap()
    return samples


def write_floats(path, samples):
    data = array("f", samples)
    if sys.byteorder != "little":
        data.byteswap()
    path.write_bytes(data.tobytes())


def variant(argument):
    name, separator, parameters = argument.partition(":")
    if (not separator or not name or name.casefold() == "input"
            or not name.replace("-", "").replace("_", "").isalnum()):
        raise argparse.ArgumentTypeError("Use name:profile[,parameter=value...]")
    return name, parameters.split(",")


def render_source(source, renderer, output, variants):
    directory = output / source.stem
    directory.mkdir(parents=True, exist_ok=True)
    samples = read_wav(source)
    peak = max(map(abs, samples))
    if not peak:
        raise ValueError(f"{source} is silent")
    calibration = -6.0 - dbfs(peak)
    write_floats(directory / "input.f32", (sample * gain(calibration) for sample in samples))

    renders = {}
    for name, options in variants:
        raw = directory / f"{name}.f32"
        result = subprocess.run([renderer, "--render", directory / "input.f32", raw, *options],
                                text=True, capture_output=True)
        if result.returncode:
            raise RuntimeError(f"Renderer failed for {source} / {name}: {result.stderr.strip()}")
        signal = read_floats(raw)
        if len(signal) != len(samples) or not all(map(isfinite, signal)):
            raise ValueError(f"Invalid renderer output for {source} / {name}")
        reduction = [float(number) for number in result.stdout.rsplit(":", 1)[1].split()]
        renders[name] = (signal, loudness(signal), dbfs(max(map(abs, signal))), reduction)

    target = min(-23.0, *(level - peak_db - 1.5 for _, level, peak_db, _ in renders.values()))
    stats = {}
    for name, (signal, level, peak_db, reduction) in renders.items():
        adjustment = target - level
        destination = directory / f"{name}.wav"
        for _ in range(4):
            multiplier = gain(adjustment)
            if peak_db + adjustment > -1.0:
                raise ValueError(f"Insufficient matching headroom for {source} / {name}")
            write_wav(destination, (sample * multiplier for sample in signal))
            playback_level = loudness(read_wav(destination))
            error = target - playback_level
            if abs(error) <= 0.1:
                break
            adjustment += error
        else:
            raise ValueError(f"Playback match outside 0.1 LU for {source} / {name}")
        stats[name] = {"render_lufs": round(level, 3), "render_peak_dbfs": round(peak_db, 3),
                       "playback_gain_db": round(adjustment, 3), "playback_lufs": round(playback_level, 3),
                       "peak_reduction_db": dict(zip(("expander", "deesser", "compressor", "limiter"), reduction))}
    return {"input_calibration_db": round(calibration, 3), "match_target_lufs": round(target, 3),
            "renders": stats}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("renderer", type=Path, help="shifis_plugin_tests executable from a Release build")
    parser.add_argument("output", type=Path)
    parser.add_argument("inputs", type=Path, nargs="+")
    parser.add_argument("--jobs", type=int, default=1, help="Number of source clips to process concurrently")
    parser.add_argument("--variant", action="append", type=variant,
                        help="name:profile[,parameter=value...] (default: dry plus all seven profiles)")
    args = parser.parse_args()
    variants = args.variant or [(name, [str(profile)]) for profile, name in
                                enumerate(("dry", "clean", "studio", "live", "room", "low", "middle", "high"))]
    if len({name.casefold() for name, _ in variants}) != len(variants):
        parser.error("Variant names must be unique")
    if len({path.stem.casefold() for path in args.inputs}) != len(args.inputs):
        parser.error("Input filenames must have distinct stems")
    if args.jobs < 1:
        parser.error("Job count must be positive")
    render = partial(render_source, renderer=args.renderer.resolve(), output=args.output.resolve(), variants=variants)
    with ProcessPoolExecutor(max_workers=min(args.jobs, len(args.inputs))) as executor:
        report = dict(zip((path.stem for path in args.inputs), executor.map(render, args.inputs)))
    (args.output / "measurements.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")


if __name__ == "__main__":
    main()
