# Quickstart: voice-leading details

```text
midigenesis_ws studio theory check --input SONG --details --style power_chords --json
ctest -R "voice_details|voice_no_change|voice_chord_labels|studio_theory|r6_theory_voice|theory_check"
```

Expected: split parts with their lines, intended parallels apart from findings, one row per part pair; without `--details` no changed byte.
([contract](contracts/voice-details.md))

## Results

Filled in during implementation.
