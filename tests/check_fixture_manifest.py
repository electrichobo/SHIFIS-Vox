"""Verify the local speech corpus used for sample-gate measurements."""

import hashlib
import json
from pathlib import Path
import sys
import wave


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python tests/check_fixture_manifest.py build-speech/inputs")
    folder = Path(sys.argv[1])
    manifest = json.loads(Path(__file__).with_name("fixture-manifest.json").read_text(encoding="utf-8"))
    for item in manifest["fixtures"]:
        path = folder / item["file"]
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        if digest != item["sha256"]:
            raise ValueError(f"Hash mismatch: {path}")
        with wave.open(str(path), "rb") as source:
            if (source.getnchannels(), source.getsampwidth(), source.getframerate()) != (1, 2, 48000):
                raise ValueError(f"Unexpected audio format: {path}")
    print(f"Verified {len(manifest['fixtures'])} fixture hashes and audio formats.")


if __name__ == "__main__":
    main()
