#!/usr/bin/env python3
"""MG-426 oracle: recompute the drum-lane labels independently of the C++ code.

Usage: python -I tests/scripts/pianoroll_drums_oracle.py <pianoroll_drums_check executable> [--program NAME]
Runs '<exe> --dump' (lines 'note<TAB>gmName<TAB>laneLabel<TAB>percussionChannel(0|1 for channel = note % 20 - 2)')
and compares with a reference built here from the General MIDI Level 1 percussion key map (S660, S661): 47 sounds on
notes 35..81, every other note has no name and the lane label "Note N"; channel 10 (zero-based 9) is percussion.
Prints 'drums oracle: N values compared, 0 mismatches' (N = 128 notes x 3 values = 384).
"""
import subprocess
import sys

GM1 = [
    "Acoustic Bass Drum", "Bass Drum 1", "Side Stick", "Acoustic Snare", "Hand Clap", "Electric Snare",
    "Low Floor Tom", "Closed Hi Hat", "High Floor Tom", "Pedal Hi-Hat", "Low Tom", "Open Hi-Hat", "Low-Mid Tom",
    "Hi-Mid Tom", "Crash Cymbal 1", "High Tom", "Ride Cymbal 1", "Chinese Cymbal", "Ride Bell", "Tambourine",
    "Splash Cymbal", "Cowbell", "Crash Cymbal 2", "Vibraslap", "Ride Cymbal 2", "Hi Bongo", "Low Bongo",
    "Mute Hi Conga", "Open Hi Conga", "Low Conga", "High Timbale", "Low Timbale", "High Agogo", "Low Agogo",
    "Cabasa", "Maracas", "Short Whistle", "Long Whistle", "Short Guiro", "Long Guiro", "Claves", "Hi Wood Block",
    "Low Wood Block", "Mute Cuica", "Open Cuica", "Mute Triangle", "Open Triangle",
]


def reference(note):
    name = GM1[note - 35] if 35 <= note <= 81 else ""
    label = name if name else f"Note {note}"
    channel = note % 20 - 2
    return name, label, "1" if channel == 9 else "0"


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main(argv):
    program = take_program(argv)
    if len(argv) != 2:
        print("usage: pianoroll_drums_oracle.py <pianoroll_drums_check> [--program NAME]")
        return 2
    if len(GM1) != 47:
        print("ERROR reference table size")
        return 1
    out = subprocess.run([argv[1], *program, "--dump"], capture_output=True, text=True, check=True).stdout
    seen = set()
    compared = mismatches = 0
    for line in out.splitlines():
        parts = line.split("\t")
        if len(parts) != 4:
            print(f"ERROR malformed line: {line!r}")
            return 1
        note = int(parts[0])
        seen.add(note)
        for got, want, what in zip(parts[1:], reference(note), ("name", "label", "percussion")):
            compared += 1
            if got != want:
                mismatches += 1
                print(f"MISMATCH note {note} {what}: got {got!r}, want {want!r}")
    if seen != set(range(128)):
        print(f"ERROR coverage: {len(seen)} of 128 notes dumped")
        return 1
    print(f"drums oracle: {compared} values compared, {mismatches} mismatches")
    return 0 if mismatches == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
