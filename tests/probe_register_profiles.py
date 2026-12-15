"""Check the register starting profiles on fixed speech samples without preference scoring."""

import argparse
from array import array
import json
from math import exp, isfinite, log10, pi, sqrt
from pathlib import Path
import subprocess
import tempfile

from match_speech import RATE, dbfs, gain, read_floats, read_wav, write_floats


def body_rms(samples):
    low60 = low200 = power = 0.0
    a60 = 1.0 - exp(-2.0 * pi * 60.0 / RATE)
    a200 = 1.0 - exp(-2.0 * pi * 200.0 / RATE)
    for sample in samples:
        low60 += a60 * (sample - low60)
        low200 += a200 * (sample - low200)
        band = low200 - low60
        power += band * band
    return sqrt(power / len(samples))


def probe(renderer, source, scratch):
    samples = read_wav(source)
    calibration = -6.0 - dbfs(max(map(abs, samples)))
    calibrated = array("f", (sample * gain(calibration) for sample in samples))
    input_path = scratch / "input.f32"
    write_floats(input_path, calibrated)
    readings = {}
    for name, profile in (("dry", 0), ("low", 5), ("middle", 6), ("high", 7)):
        output_path = scratch / "output.f32"
        result = subprocess.run([renderer, "--render", input_path, output_path, str(profile)],
                                text=True, capture_output=True)
        if result.returncode:
            raise RuntimeError(f"{source.name} / {name}: {result.stderr.strip()}")
        output = read_floats(output_path)
        if len(output) != len(samples) or not all(map(isfinite, output)):
            raise ValueError(f"{source.name} / {name}: invalid output")
        peak = max(map(abs, output))
        if profile and peak > gain(-1.5) + 0.0001:
            raise ValueError(f"{source.name} / {name}: sample ceiling exceeded")
        readings[name] = {"sample_peak_dbfs": round(dbfs(peak), 2),
                          "body_60_200_hz_dbfs": round(dbfs(body_rms(output)), 2)}
    return {"input_calibration_db": round(calibration, 2), "readings": readings}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("renderer", type=Path)
    parser.add_argument("report", type=Path)
    parser.add_argument("inputs", type=Path, nargs="+")
    args = parser.parse_args()
    results = {}
    with tempfile.TemporaryDirectory() as directory:
        scratch = Path(directory)
        for source in args.inputs:
            results[source.stem] = probe(args.renderer.resolve(), source, scratch)
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(f"Checked {len(results)} fixtures and four render paths each.")


if __name__ == "__main__":
    main()
