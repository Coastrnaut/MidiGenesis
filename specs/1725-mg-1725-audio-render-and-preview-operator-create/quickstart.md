# Quickstart: audio of a given revision

```powershell
ctest --preset agent-ninja-release -R "^backlog\.cap_0266\.ac01_render_revision_audio_headless$"
```

Expected: the check builds a song with two versions, exports the older one and compares the bytes; it ends with
`studio_album_export_check render_revision: OK`. By hand:

```powershell
midigenesis_ws studio log --project song --json
midigenesis_ws studio export --project song --format wav --revision <ID> --out out --json
```

See [contracts/export-wav.md](contracts/export-wav.md) for the answers.

## Fail check

2026-12-21, on c5ab6b5efd with the version choice replaced by the head: `backlog.cap_0266.ac01_render_revision_audio_headless` failed ("the sound is the older version's", "the version is named", and the refusal of an unknown version). Code restored; the test passes.
