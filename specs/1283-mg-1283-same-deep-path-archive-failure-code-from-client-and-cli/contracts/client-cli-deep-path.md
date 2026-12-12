# Contract: deep-path archive failure across surfaces

- Client (`Client(...).run('export', ...)`) and direct `midigenesis_ws studio export --format archive` on the planted
  deep project at equal depth: same exit, same `error.code` = `ws.archive.path_too_long`, both messages contain
  "characters" and "259" and neither contains "permission" or "extracted".
- Test prints `studio_client_archive_deep_path: OK` (Windows) or `studio_client_archive_deep_path: OK (no path limit on this
  platform; both exported)` elsewhere.
