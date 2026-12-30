# Quickstart: Score notes follow the key signature

After the Release build (see CLAUDE.md for the wrapper with the build token):

```text
ctest --preset agent-ninja-release -R "core.mg5349|core.mg4194|musicxml|cli.score_check|mg4292_muted_part|r6_studio_export_manifest"
```

Expected: all pass. By hand: export a song in F# major with a note on each step of the scale and open score.musicxml in a notation program. The staff
has six sharps and no note of the scale has an accidental.
