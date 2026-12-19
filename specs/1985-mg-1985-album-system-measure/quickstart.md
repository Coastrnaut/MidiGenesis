# Quickstart: MG-1985

Build the Release preset, then:

```text
ctest --preset agent-ninja-release -R "^album\.cadence_across_key_change$"
```

Expected: `section_cadence_check: OK`. The test builds a C major song with a key change to F major and checks
PAC (C), HC (F), PC (C) and the F major PAC variant, and that the whole-song-key reading gives PAC for the HC section.
