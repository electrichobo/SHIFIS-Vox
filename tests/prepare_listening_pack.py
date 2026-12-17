"""Package existing level-matched speech renders for blinded listening."""

import argparse
import csv
import hashlib
import json
from math import log10
from pathlib import Path
import random
import shutil

from match_speech import loudness, read_wav


VARIANTS = ("dry", "clean", "studio", "live", "room", "low", "middle", "high")
LABELS = "ABCDEFGH"
SOURCE_DIRS = {
    "conversation-yap-04692967d40e-ch0": "conversation-013",
    "conversation-yap-04692967d40e-ch1": "conversation-013",
    "consumer-osf-1898-neutral": "osf-013",
}


def digest(path):
    result = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            result.update(block)
    return result.hexdigest()


def verify_render(path, target):
    samples = read_wav(path)
    if not samples:
        raise ValueError(f"Empty render: {path}")
    peak = max(abs(sample) for sample in samples)
    peak_dbfs = 20 * log10(max(peak, 1e-12))
    measured = loudness(samples)
    if abs(measured - target) > 0.1:
        raise ValueError(f"Playback level outside 0.1 LU: {path}: {measured:.3f}")
    if peak_dbfs > -0.98:
        raise ValueError(f"Playback peak exceeds -1 dBFS: {path}: {peak_dbfs:.3f}")
    return round(measured, 3), round(peak_dbfs, 3)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path("build-speech"))
    parser.add_argument("--output", type=Path, default=Path("build-speech/listening-013"))
    parser.add_argument("--seed", type=int, default=20261217)
    args = parser.parse_args()
    root = args.root
    output = args.output
    if output.exists():
        parser.error(f"Output already exists; choose a new path: {output}")

    manifest = json.loads(Path(__file__).with_name("fixture-manifest.json").read_text(encoding="utf-8"))
    reports = {
        name: json.loads((root / name / "measurements.json").read_text(encoding="utf-8"))
        for name in ("bulk-013", "conversation-013", "osf-013")
    }
    rng = random.Random(args.seed)
    key = {}
    inventory = []
    score_rows = {"established": [], "content-review": []}

    for fixture in manifest["fixtures"]:
        name = Path(fixture["file"]).stem
        source = root / "inputs" / fixture["file"]
        if digest(source) != fixture["sha256"]:
            raise ValueError(f"Fixture hash differs from manifest: {source}")
        source_dir = SOURCE_DIRS.get(name, "bulk-013")
        report = reports[source_dir][name]
        target = report["match_target_lufs"]
        if target > -23.0:
            raise ValueError(f"Unexpected playback target: {name}: {target}")
        variants = list(VARIANTS)
        for variant in variants:
            if variant not in report["renders"]:
                raise ValueError(f"Missing render report: {name}/{variant}")
            path = root / source_dir / name / f"{variant}.wav"
            measured, peak_dbfs = verify_render(path, target)
            inventory.append((name, variant, path, digest(path), measured, peak_dbfs))

    output.mkdir(parents=True)
    for group in score_rows:
        (output / "pack" / group).mkdir(parents=True)

    by_name = {}
    for row in inventory:
        by_name.setdefault(row[0], {})[row[1]] = row

    numbers = {"established": 0, "content-review": 0}
    hashes = []
    for fixture in manifest["fixtures"]:
        name = Path(fixture["file"]).stem
        group = "content-review" if "provisional" in fixture.get("status", "") else "established"
        numbers[group] += 1
        clip = f"S{numbers[group]:02d}"
        order = list(VARIANTS)
        rng.shuffle(order)
        key[f"{group}/{clip}"] = {"fixture": fixture["file"], "variant_by_label": dict(zip(LABELS, order))}
        for label, variant in zip(LABELS, order):
            _, _, source, source_hash, measured, peak_dbfs = by_name[name][variant]
            destination = output / "pack" / group / f"{clip}-{label}.wav"
            destination.write_bytes(source.read_bytes())
            if digest(destination) != source_hash:
                raise ValueError(f"Copy hash mismatch: {destination}")
            hashes.append({"file": str(destination.relative_to(output / "pack")).replace("\\", "/"),
                           "sha256": source_hash, "lufs": measured, "peak_dbfs": peak_dbfs})
            score_rows[group].append([clip, label, "", "", "", "", "", "", "", ""])

    for group, rows in score_rows.items():
        path = output / "pack" / f"{group}-scores.csv"
        with path.open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(("clip", "take", "clarity_1_to_5", "body_1_to_5", "sibilance_1_to_5",
                             "word_endings_1_to_5", "noise_room_1_to_5", "pumping_1_to_5",
                             "overall_rank_1_to_8", "notes"))
            writer.writerows(rows)

    (output / "answer-key.json").write_text(json.dumps(key, indent=2) + "\n", encoding="utf-8")
    (output / "pack" / "integrity.json").write_text(json.dumps(hashes, indent=2) + "\n", encoding="utf-8")
    (output / "pack" / "START.md").write_text(
        "# SHIFIS-Vox listening pack\n\n"
        "Play each S-number's eight takes at the same player volume. Turn player normalization and sound effects off. "
        "The mono 48 kHz WAVs were matched within 0.1 LU of their clip's playback target. "
        "The letters hide the dry reference and seven factory profiles; the answer key is outside this pack.\n\n"
        "Score the established set first. Rate clarity, body, sibilance, word endings, room/noise naturalness, and pumping "
        "from 1 (poor) to 5 (good). Rank the eight takes for each S-number from 1 (best) to 8 (worst); ties are fine. "
        "Use notes for an audible defect and its timestamp. Do not change presets from one listener or one recording.\n\n"
        "The content-review set has three provisional recordings. Check that the passage is usable speech, note clipping, "
        "device processing, bandwidth limits, and unnatural gaps before scoring sound. Its results are exploratory. "
        "The conversation excerpts come from a lossy preview; do not use them to judge fine sibilance. "
        "The computer-microphone sequence joins six separately recorded sentences.\n\n"
        "Sources and license details are in SOURCES.md.\n",
        encoding="utf-8",
    )
    (output / "pack" / "SOURCES.md").write_text(
        "# Sources and attribution\n\n"
        "These recordings are for evaluation. The takes contain genuine speech and, in some cases, "
        "controlled room, noise, click, or plosive treatments. Profile output and playback gain change the source audio.\n\n"
        "- CMU ARCTIC bdl and slt: Carnegie Mellon University, 2003; BSD-style terms in CMU-COPYING.txt. "
        "https://www.festvox.org/cmu_arctic/\n"
        "- VOiCES clean speech, measured room impulse, and babble: SRI International and Lab41, CC BY 4.0. "
        "https://registry.opendata.aws/lab41-sri-voices/\n"
        "- VCTK speakers p236, p260, and p281: Yamagishi, Veaux, and MacDonald, CC BY 4.0. "
        "https://doi.org/10.7488/ds/2645\n"
        "- Open Yap 1K sample conversation preview: The Agentic Data Company, CC BY 4.0. "
        "https://huggingface.co/datasets/TheAgenticDataCompany/open-yap-1k\n"
        "- Trustworthy Intent in Speech, speaker 1898: Maltezou-Papastylianou, Scherer, and Paulmann, CC BY 4.0. "
        "https://doi.org/10.17605/OSF.IO/45D8J\n\n"
        "The repository's VALIDATION.md and local build-speech/PROVENANCE.md record exact fixture recipes and hashes. "
        "This pack contains no answer key.\n",
        encoding="utf-8",
    )
    shutil.copyfile(root / "originals" / "CMU-COPYING.txt", output / "pack" / "CMU-COPYING.txt")
    print(f"Prepared {len(hashes)} verified takes: {numbers['established']} established and "
          f"{numbers['content-review']} provisional clips. Pack: {output / 'pack'}")


if __name__ == "__main__":
    main()
