# Quickstart: MG-5403

```text
ctest --preset agent-ninja-release -R "^(core\.early_note|core\.full_song_standalone|core\.engine_that_played\.compose_draft)$"
```

By hand, in an empty folder:

```text
midigenesis_ws create song --title t
midigenesis_ws compose song --preset synthwave --form A:8,B:8 --seed 7 --rounds 0 --json
```

Expected: `clipped_notes` is 5 (before the change 11). Export the named branch with `--format mgproj`: the pad has the notes 52, 55, 67 and
71 at tick 15359 with the lengths 3883, 3838, 3751 and 3810.
