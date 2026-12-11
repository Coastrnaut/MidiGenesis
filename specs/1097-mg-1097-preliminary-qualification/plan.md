# Implementation Plan: Preliminary qualification (phase 6A)

**Branch**: `specs/r8-next2` (spec folder `specs/1097-mg-1097-preliminary-qualification`) | **Date**: 2026-12-11 |
**Spec**: [spec.md](spec.md)

## Summary

No new checklist, verdict or check program. MG-1097 supplies (a) committed data: the owner task record template, the
host report template, the starter MIDI review-list format and the planted evidence sets with their expected-status
table; (b) one CMake driver `cmake/qualification.cmake` with three modes: `bind-technical` (calls MG-1051's
`cmake/release_candidate.cmake -DMODE=bind` once per product area from the area's targeted-run log and, for
offline_first_song, the MG-1096 record), `bind-owner` (binds an owner-filled task, host or rights record after
checking its fields) and `summary` (runs `release_candidate.cmake -DMODE=evaluate` and sorts its `area <id> <status>`
lines into the five summary sections); (c) one CTest `governance.r8_qualification` that drives the planted sets
through the real binder and evaluator and compares with the hand-written table. Records live in
`.autonomy/evidence/MG-1097/<candidate-sha>/`, never in the candidate tree.

## Technical Context

**Language/Version**: CMake script mode (3.28+); C++ only through the existing `mg_repo_check release-checklist`

**Primary Dependencies**: MG-1051 (`tools/release/checklist.json`, `cmake/release_candidate.cmake`,
`mg_repo_check release-checklist`), MG-1096 record (`mg.first_song_record/1`), MG-1091 DAW evidence (REAPER v3 run log)

**Storage**: gitignored `.autonomy/evidence/MG-1097/<sha>/` (records, copied evidence files, summary)

**Testing**: CTest `governance.r8_qualification` (planted git repository as in MG-1051's release_candidate fixture;
SKIPPED without git), run through the test token

**Target Platform**: Windows of record; the driver is portable CMake

**Project Type**: tooling data and a CMake driver

**Performance Goals**: n/a

**Constraints**: no docs read; no write to the repository; no change to the MG-1051 checklist or evaluator (FR-001);
decision stays HOLD (FR-013); owner kinds only from owner-filled files

**Scale/Scope**: 6 technical areas, 5 owner tasks, 1-2 host reports, the installed sample list (4 MIDI files today)

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains: CMake/C++ only, no Python | pass |
| IV Verified MIDI correctness: midi_daw technical row comes from the SMF v3 product run | pass |
| V Evidence-backed delivery: every row bound to an exact SHA with digests; planted negatives | pass |
| VI No unsupported claims: summary never calls an area qualified without all kinds; missing = unavailable/not_run | pass |
| VII Provenance and licence: starter MIDI rights review per file, no copied songs, kept apart from experiment output | pass |

Post-design re-check: pass.

## Project Structure

```text
specs/1097-mg-1097-preliminary-qualification/   plan, research, data-model, quickstart, contracts/qualification.md
cmake/qualification.cmake                       new driver (bind-technical, bind-owner, summary)
tools/release/templates/owner_task.json         owner task template (new)
tools/release/templates/host_report.json        host report template (new)
tools/release/templates/starter_review.json     starter MIDI review-list format (new)
tests/governance/r8/qualification.cmake         planted sets driver (S1, appended in merge order)
tests/governance/r8/qualification/              planted sets + expected_status.tsv (hand-written)
```

**Structure Decision**: templates sit beside the MG-1051 checklist under tools/release (machine resources, not docs);
the test goes in tests/governance/r8 per shared key S1 (MG-1051's own fixture sits in tests/governance/repo_structure;
MG-1097 does not move it).

## Complexity Tracking

None.
