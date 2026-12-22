# Research: MG-1830

- Decision: a flag on `LegacyRead`, checked in `cmdImport`. Rationale: the studio `--input` route (studio_core.cpp:1139) and analysis callers
  share the reader and may use plans without sections; the clarification limits the guard to `midigenesis_ws import`. Alternatives: refuse in
  the reader (rejected: changes studio commands); refuse in `importLegacy` (rejected: runs after the folder is created and also serves studio).
- Decision: reuse `ws.import.plan` and exit 5. Rationale: an unusable plan is already that refusal; scripts keep one code. Alternative: a new
  code (rejected: no need).
