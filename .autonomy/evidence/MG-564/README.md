# MG-564 Corruption recovery: evidence

Source base: the MG-563 commit (the feature commit follows it). Host: owner's Windows 11 development machine, MSVC + Qt
6.11.1, other worktree builds running concurrently. Light-check policy: Release build + targeted ctest, Qt-free core
Release build + core ctest; Debug not built here. Bytes are damaged in copies only.

| Log | What |
|---|---|
| build-red.log, red-phase.log | First run of the campaign before any repair: 11 silent copies in `databasePages`, two slots failing on the tamper step itself (a STRICT table refused text concatenation; fixed in the test with bound values), the archive slot over the 5-minute limit |
| red-phase-diagnostics.txt | The same 11 silent copies with the differing values: timestamps such as `20:54:04` damaged to `20:54` + backquote + `04`, and an event payload `"target":null` damaged to `"target":4ull`; every detection layer had passed |
| build-fix.log, build-release.log | Release builds after the repair (/W4 /WX clean) |
| test_fault_corruption-output.txt | QtTest output after the repair (one MG-564 line per slot) |
| ctest-release-first.log | First regression run with the record checks: 186/187, `test_transcript_controls` failed because its fixture stores an empty string in JSON columns (the record types use "" for "not set"); the checks now accept an empty string and still reject malformed JSON |
| ctest-release.log | Regression ctest after that correction (workspace, backup, restore, archive, fault_, recovery, history, session, journal, budget, audit, crash, powerloss, migration, transcript, health, sqlite, studio disk, governance, docs): 187/187 passed |
| core-build.log, core-ctest.log | Qt-free core-only Release build (exit 0; the repair is in the Qt adapter, core unchanged) and core tests (workspace, fault_, backup, restore, archive): 54/54 passed |
| analyze.md | /speckit-analyze report |

Defect found and fixed: `integrityProblems()` (integrity_check, foreign_key_check, blob re-hash) did not look at the shape
of values, so a damaged byte inside a stored timestamp or a JSON document left a song that opened, verified and decoded
cleanly while a stored row differed. It now also checks every timestamp column for the exact UTC form and every JSON
column with `json_valid` (constant statements, one per schema column; specs/564-.../contracts/record-checks.md).

Results after the repair (seeds 564 and 565):

| Family | Copies | Outcome |
|---|---|---|
| Song file pages (4 offsets on each of 114 pages, 13 header fields, 200 seeded) | 669 | 314 detected, 355 harmless (every table byte-identical), 0 silent |
| Stored content blobs (one copy each) | 16 | 16 detected |
| Backups (every 509th database byte, every 13th manifest byte) | 1513 | 1506 refused with nothing left behind, 7 accepted and equal to the backup |
| Archives (every 1021st byte, last 120 bytes, 60 seeded) | 650 | 630 refused with nothing created, 20 imported equal to the source |
| Interrupted journal (141 frames: every boundary, every mid-frame, 3 damaged frames) | 286 | every case on an acknowledged version with its exact history, integrity clean |

Recovery options for detected damage: the health guard refuses writes (ws.health.corrupt) with an action for each issue,
read-only inspection reads the whole history, a verified backup restores as a new folder equal to the backup, the damaged
file's bytes stay unchanged. Originals, backups and archives are hashed before and after: unchanged.

Limits: one changed byte per copy (XOR) or a truncation; a change that keeps a value well-formed (for example one digit
for another in a timestamp, or a letter inside a name) in a column without a content hash is not detectable without
per-record checksums (a follow-up, not claimed). No real failing media. No network code involved.
