"""Assemble six OSF TIS neutral utterances into one sample-gate fixture."""

from array import array
import argparse
import hashlib
from pathlib import Path
import sys
import wave


SOURCES = (
    ("1898_wym_n01c.wav", "bee54cd3c36d4532fd3c158615443b2d8a953a4a1ac6bb5d756ee6e530fc023f"),
    ("1898_wym_n02c.wav", "7d21ea8629d77ec28f5ff58f895a5d0f3f69145d08e03ab27cd0bf7ecd5883de"),
    ("1898_wym_n03.wav", "feecb28d9bac02be9b63c8efd4a0e607ce0e4941eada107149964631275a5e20"),
    ("1898_wym_n04c.wav", "3a06e9e1a00bfc028eddb0136b136f5cca8b6c05837b3a4493a4ae344fe1f357"),
    ("1898_wym_n05c.wav", "d08e8a0a84d2848800edb41c952477ad5f5e67fa84f6dfd62eca348fb812bc66"),
    ("1898_wym_n06.wav", "9292e4c7c80adb9d532b53bf7e78b8e348ad2ed4b405e7bd81bbba169ccb0b0d"),
)
RATE = 48000


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source_dir", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    clips = []
    for name, expected_hash in SOURCES:
        source = args.source_dir / name
        if hashlib.sha256(source.read_bytes()).hexdigest() != expected_hash:
            raise ValueError(f"Unexpected OSF source hash: {name}")
        with wave.open(str(source), "rb") as wav:
            if (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) != (1, 2, RATE):
                raise ValueError(f"Unexpected OSF source format: {name}")
            pcm = array("h", wav.readframes(wav.getnframes()))
        if sys.byteorder != "little":
            pcm.byteswap()
        clips.append(pcm)
    joined = array("h", [0]) * (RATE * 3 // 4)
    for index, pcm in enumerate(clips):
        if index:
            joined.extend(array("h", [0]) * (RATE * 3 // 10))
        joined.extend(pcm)
    joined.extend(array("h", [0]) * RATE)
    peak = max(map(abs, joined))
    scale = (10 ** (-6 / 20) * 32768) / peak
    output = array("h", (max(-32768, min(32767, round(sample * scale))) for sample in joined))
    if sys.byteorder != "little":
        output.byteswap()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(args.output), "wb") as wav:
        wav.setparams((1, 2, RATE, 0, "NONE", "PCM"))
        wav.writeframes(output.tobytes())
    print(args.output.name, hashlib.sha256(args.output.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
