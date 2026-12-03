#!/usr/bin/env python3
"""MG-416 oracle: recompute the piano keyboard labels and key colours independently of the C++ code.

Usage: python -I tests/scripts/pianoroll_keyboard_oracle.py <pianoroll_keyboard_check executable> [--program NAME]
Runs '<exe> --dump' (lines 'pitch convention label black') and compares every value with a reference built from the
MIDI note-number definition: key number 0..127, 12 pitch classes per octave starting at C, sharps spelling,
black keys are the five pitch classes C#, D#, F#, G#, A# (on a piano keyboard: the raised keys), and the octave label
of pitch p is p // 12 + (m - 5) where m is the octave label chosen for MIDI 60 (3, 4 or 5).
Prints 'keyboard oracle: N values compared, 0 mismatches' on success (N = 128 x 3 x 2 = 768).
"""
import subprocess
import sys

NAMES = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
CONVENTIONS = {"C3": 3, "C4": 4, "C5": 5}


def reference(pitch, middle):
    name = NAMES[pitch % 12]
    octave = pitch // 12 + (middle - 5)
    return name + str(octave), 1 if "#" in name else 0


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
        print("usage: pianoroll_keyboard_oracle.py <pianoroll_keyboard_check> [--program NAME]")
        return 2
    out = subprocess.run([argv[1], *program, "--dump"], capture_output=True, text=True, check=True).stdout
    seen = set()
    compared = mismatches = 0
    for line in out.splitlines():
        parts = line.split()
        if len(parts) != 4:
            print(f"ERROR malformed line: {line!r}")
            return 1
        pitch, conv, label, black = int(parts[0]), parts[1], parts[2], int(parts[3])
        seen.add((pitch, conv))
        ref_label, ref_black = reference(pitch, CONVENTIONS[conv])
        for got, want, what in ((label, ref_label, "label"), (black, ref_black, "black")):
            compared += 1
            if got != want:
                mismatches += 1
                print(f"MISMATCH pitch {pitch} {conv} {what}: got {got!r}, want {want!r}")
    expected = {(p, c) for p in range(128) for c in CONVENTIONS}
    if seen != expected:
        print(f"ERROR coverage: {len(seen)} of {len(expected)} pitch/convention pairs dumped")
        return 1
    print(f"keyboard oracle: {compared} values compared, {mismatches} mismatches")
    return 0 if mismatches == 0 else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
