# MG-551 evidence

Performance gate runs are in `run-*/` (see `docs/round3/performance/gate.md`); the red phase and verification logs are
alongside.

## Amendment 2026-12-01: 1,000,000-note .mgproj import (follow-up)

The gate listed "importing a 1,000,000-note .mgproj fails outright (`json.too_large`)" as a blocker. Cause: `loadProject`
parsed the project body with the general `Json::Limits` default (64 MiB of text, 10,000,000 elements); the notes1m
project file is 94,910,181 bytes. Fix: the project reader and the MG-332 legacy importer use documented project bounds
(`include/midigenesis/core/project.h`): file and JSON text at most 256 MiB (`kMaxProjectFileBytes`), depth 128, at most
12,000,000 JSON elements (`kMaxProjectJsonElements`). Hostile input is still refused (element bomb `json.too_many`,
nesting bomb `json.too_deep`, file over 256 MiB `io.too_large`). Every other JSON reader keeps the general default.

Test: `core.project_large_import` imports the MG-543 notes1m fixture in optimized builds (fingerprint and note count
preserved, legacy reader drops nothing) and notes100k in every build. Logs: `followup-20261201/red-phase.log` (fails with
`json.too_large`), `followup-20261201/green-core-release.log`. Nothing was re-measured: the import_mgproj notes1m row of
the gate stays a failed row until the next gate run measures it. Also recorded in `docs/round3/migration.md`.
