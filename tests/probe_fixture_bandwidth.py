"""Summarize speech fixture levels and high-frequency content without auditioning it."""

import argparse
import json
import wave
from pathlib import Path

import numpy as np


BANDS_HZ = [(1000, 4000), (4000, 6000), (6000, 8000), (8000, 10000),
            (10000, 12000), (12000, 16000), (16000, 20000)]


def inspect(path: Path) -> dict:
    with wave.open(str(path), "rb") as reader:
        rate = reader.getframerate()
        channels = reader.getnchannels()
        width = reader.getsampwidth()
        frames = reader.getnframes()
        if channels != 1 or width != 2:
            raise ValueError(f"{path}: expected mono PCM16")
        samples = np.frombuffer(reader.readframes(frames), dtype="<i2").astype(np.float64) / 32768.0

    size = 2048
    hop = size // 2
    if len(samples) < size:
        raise ValueError(f"{path}: too short for analysis")
    windows = np.lib.stride_tricks.sliding_window_view(samples, size)[::hop]
    rms = np.sqrt(np.mean(windows * windows, axis=1))
    active_floor = max(10 ** (-45 / 20), float(np.max(rms)) * 10 ** (-35 / 20))
    active = windows[rms >= active_floor]
    if len(active) == 0:
        raise ValueError(f"{path}: no active windows")

    spectrum = np.fft.rfft(active * np.hanning(size), axis=1)
    power = np.mean(np.abs(spectrum) ** 2, axis=0)
    freqs = np.fft.rfftfreq(size, 1 / rate)
    band_power = []
    for low, high in BANDS_HZ:
        bins = (freqs >= low) & (freqs < high)
        band_power.append(float(np.mean(power[bins])) if np.any(bins) else 0.0)
    reference = max(band_power[0], 1e-30)
    relative = {f"{low}-{high}": round(10 * np.log10(max(value, 1e-30) / reference), 1)
                for (low, high), value in zip(BANDS_HZ, band_power)}

    return {
        "file": path.name,
        "sample_rate": rate,
        "duration_seconds": round(frames / rate, 3),
        "active_window_fraction": round(len(active) / len(windows), 3),
        "sample_peak_dbfs": round(20 * np.log10(max(float(np.max(np.abs(samples))), 1e-30)), 2),
        "near_full_scale_samples": int(np.count_nonzero(np.abs(samples) >= 32760 / 32768)),
        "band_db_relative_to_1_4khz": relative,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wav", type=Path, nargs="+")
    args = parser.parse_args()
    print(json.dumps([inspect(path) for path in args.wav], indent=2))


if __name__ == "__main__":
    main()
