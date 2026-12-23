"""Does an edit in one section change the notes of any other cell (one part in one section)?

Reads the saved songs of RP-606 (28 plans, seeds 7101 to 7110). "base" is the plan as it is,
"T8S2" is the same plan with TENSION 0.8 in section 2 only. No product program is started.
Usage: python -I cells.py <folder f1 of runs-7>
"""
import gzip
import json
import os
import sys

FOLDER = sys.argv[1]
SEEDS = [str(s) for s in range(7101, 7111)]


def load(song, setting):
    with gzip.open(os.path.join(FOLDER, f"{song}.{setting}.json.gz")) as f:
        return json.load(f)


def cells(version):
    """{(part, section number): notes}, a note belongs to the section in which it starts."""
    meter = version["time"]["meters"][0]
    bar = version["time"]["ppq"] * 4 * meter["numerator"] // meter["denominator"]
    out = {}
    for track in version["tracks"]:
        for number, (first, length) in enumerate(version["sections"], 1):
            start, end = first * bar, (first + length) * bar
            out[track["name"], number] = sorted(map(tuple, (n for n in track["notes"] if start <= n[0] < end)))
    return out


def count(songs, shift=0):
    """shift 1 compares neighbouring seeds: the planted failure, it must find changed cells."""
    total = changed = moving = moving_changed = inside = 0
    songs_changed, songs_moving, one_metre = set(), set(), 0
    for song in songs:
        base, edited = load(song, "base"), load(song, "T8S2")
        one_metre += len(base[SEEDS[0]]["time"]["meters"]) == 1
        if len(base[SEEDS[0]]["time"]["meters"]) != 1:
            continue
        a = [cells(base[s]) for s in SEEDS]
        b = [cells(edited[s]) for s in SEEDS]
        for key in a[0]:
            if not any(x[key] for x in a):
                continue  # a silent cell can show nothing
            versions = [b[(i + shift) % 10][key] != a[i][key] for i in range(10)]
            if key[1] == 2:
                inside += any(versions)
                continue
            depends = len({tuple(x[key]) for x in a}) > 1
            total += 1
            changed += any(versions)
            moving += depends
            moving_changed += depends and any(versions)
            if depends:
                songs_moving.add(song)
            if any(versions):
                songs_changed.add(song)
    print(f"songs with one metre: {one_metre} of {len(songs)}")
    print(f"cells outside section 2: {total}, changed: {changed} (songs: {len(songs_changed)})")
    print(f"of these, cells whose notes depend on the seed: {moving} in {len(songs_moving)} songs, changed: {moving_changed}")
    print(f"cells in section 2 that changed: {inside}")


if __name__ == "__main__":
    names = sorted({f.split(".")[0] for f in os.listdir(FOLDER) if f.endswith(".T8S2.json.gz")})
    print("same seed on both sides")
    count(names)
    print("planted failure: the next seed on the edited side")
    count(names, shift=1)
