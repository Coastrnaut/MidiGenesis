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

To be recorded after implementation: the version choice replaced by the head.
