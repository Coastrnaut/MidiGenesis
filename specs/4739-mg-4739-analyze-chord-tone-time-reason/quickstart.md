# Quickstart

```text
ctest --preset agent-ninja-release -R "^cli\.analyze"
```

Expected: all pass. `cli.analyze_no_chords` checks a plan without chords, a MIDI file and a project with chords.

For SC-002, once: analyse the same project with chords with the program before and after the change and compare the two files byte by
byte (`fc /b`). Expected: no difference.
