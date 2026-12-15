"""Extract fixed mono conversation fixtures from the Open Yap MP3 preview.

Requires NumPy and FFmpeg. The manifest records hashes for the source and output;
FFmpeg decoding differences can change the final PCM hash between versions.
"""

import argparse
import hashlib
from pathlib import Path
import subprocess
import wave

import numpy as np


SOURCE_SHA256 = "8195988ab1864957ab1a7a611ad4b78c40651f91fcc47c2fb1fe81fced54b57b"
EXCERPTS = ((0, 219), (1, 161))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="conv_04692967d40e.mp3")
    parser.add_argument("output", type=Path, help="Fixture output directory")
    parser.add_argument("--ffmpeg", default="ffmpeg", help="FFmpeg executable")
    args = parser.parse_args()
    if hashlib.sha256(args.source.read_bytes()).hexdigest() != SOURCE_SHA256:
        raise ValueError("Unexpected Open Yap preview source hash")
    args.output.mkdir(parents=True, exist_ok=True)
    command = [args.ffmpeg, "-hide_banner", "-loglevel", "error", "-i", str(args.source),
               "-t", "300", "-f", "f32le", "-acodec", "pcm_f32le", "-ac", "2", "-ar", "48000", "-"]
    decoded = subprocess.run(command, stdout=subprocess.PIPE, check=True).stdout
    samples = np.frombuffer(decoded, dtype="<f4").reshape(-1, 2)
    for channel, start in EXCERPTS:
        excerpt = samples[start * 48000:(start + 20) * 48000, channel].copy()
        peak = float(np.max(np.abs(excerpt)))
        if peak <= 0 or not np.isfinite(peak):
            raise ValueError(f"Invalid source peak on channel {channel}")
        excerpt *= 10 ** (-6 / 20) / peak
        padded = np.concatenate((np.zeros(36000, dtype=np.float32), excerpt,
                                 np.zeros(48000, dtype=np.float32)))
        pcm = np.clip(np.rint(padded * 32768), -32768, 32767).astype("<i2")
        path = args.output / f"conversation-yap-04692967d40e-ch{channel}.wav"
        with wave.open(str(path), "wb") as target:
            target.setparams((1, 2, 48000, 0, "NONE", "PCM"))
            target.writeframes(pcm.tobytes())
        print(path.name, hashlib.sha256(path.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
