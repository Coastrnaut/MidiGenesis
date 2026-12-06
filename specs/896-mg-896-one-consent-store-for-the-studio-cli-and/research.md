# Research: One consent store (MG-896)

## R1 Store of record
- Decision: one per-user JSON file in the Qt-free workspace layer.
- Rationale: consent is the person's decision; a song copied, archived or shared must not carry consent (Studio 2.0
  privacy rules). Both routes already link mg_core.
- Alternatives: song workspace rows for both routes (window grants exist before any song is open, and consent would
  travel with archives); QSettings for both (Qt in the core path, CLI would need Qt; the core CLI preset is Qt-free).

## R2 Binding song grants
- Decision: project id plus a random per-song anchor in the song's view preferences.
- Rationale: pinned runs (`--seed` + `--clock`, MG-883 `pinnedRunSeed`) mint the same project id again; project id
  alone would let a new song inherit an old grant (a silent grant).
- Alternatives: project id only (rejected above); a per-song store file (two stores again).

## R3 Concurrency
- Decision: exclusive lock file with bounded wait (5 s, 25 ms steps), stale-lock removal after 60 s, write to a
  temporary file and `std::filesystem::rename` over the store (atomic replace on NTFS within one directory).
- Rationale: parallel CLI processes (experiment scripts start up to 4 helpers) must not lose a grant; no new library.
- Alternatives: Windows `LockFileEx` (platform code in the core; the exclusive-create lock is portable and enough).

## R4 Legacy import and revocation
- Decision: import once with a marker; never delete the legacy location on import; remove the legacy QSettings key on
  revoke; keep markers on revoke-all.
- Rationale: no consent lost (FR-006/007), revoked stays revoked even for an older build (clarification Q5).

## R5 Test isolation
- Decision: the final block of tests/CMakeLists.txt sets `MIDIGENESIS_CONSENT_STORE` per test to a file under the
  build tree.
- Rationale: tests must never read or write the person's store; one file per test avoids cross-test interference.
