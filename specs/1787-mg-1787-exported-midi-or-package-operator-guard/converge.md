# Outside converge: MG-1787
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged
This replaces the author's own converge.md of 2026-12-22 (slot 5); that version stays in Git history.

Entry chain ("EX"): `midigenesis_ws export DIR --out FILE --format F` — src/cli_ws/main.cpp:52 mg::wscli::run →
src/cli_ws/ws_cli.cpp:2790 cmdExport → :724-751 (format table :706-720; mismatch refusal :741-751, before the
inside-workspace/exists/folder checks :753-759 and the store open :762).
Gate test: backlog.cap_0300.ac01_refuse_export_format_not_matching_fi (tier_gate), registered tests/cli/CMakeLists.txt:1376-1381,
runs the real midigenesis_ws through tests/cli/ws_export_extension_guard.cmake; gate 2: Passed.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | EX ws_cli.cpp:741-751 (lowerExt, extensionsOf) | yes | backlog.cap_0300.ac01_refuse_export_format_not_matching_fi (tier_gate): 15 pairs + `take` + `take.txt`, `_refused EQUAL 17` (guard :115) | Passed | exit 2 `ws.cli.usage` | ac01 | — |
| FR-002 | EX ws_cli.cpp:747-749 message; archive text kept :739-740 | yes | ac01 (regex guard :84-88 on stderr and the --json message) | Passed | "--format mid writes .mid or .midi; the name 'take.mgproj' ends with '.mgproj', so nothing was written; give a matching name or leave out --format"; help line ws_cli.cpp:215 | ac01 (refusal text); help line not checked | — |
| FR-003 | EX: refusal returns before any write | yes | ac01 (state before/after per case; keep.mgproj with --overwrite unchanged) | Passed | — | — | — |
| FR-004 | EX: check at :741 precedes insideDir :753, exists :756, folder :759, store open :762 | yes | ac01 (refusal independent of disk: missing and existing targets) | Passed | — | — | — |
| FR-005 | EX: write path :762-785 unchanged; no --format path uses formatForExtension :730 | yes | ac01 (accepted names write; guessed .mid equals --format mid bytes); cli.ws_* suite | Passed | — | — | — (same-build comparison only, LOW) |
| FR-006 | test-only planted fault (process requirement) | n/a (process: test design) | ac01 planted cli-ws-export-output (guard :170-176) | Passed | — | — | — |
| SC-001 | as FR-001 | yes | ac01 | Passed | — | — | — |
| SC-002 | EX accepted names take.mid, take.MIDI, take.mgproj, take.json, take.mgarchive | yes | ac01 | Passed | — | — | — |
| SC-003 | planted run | n/a (process) | ac01 | Passed | — | — | — |
| SC-004 | as FR-005 | yes | ac01 | Passed | — | — | — |

## Gaps
None. (LOW note: FR-005/SC-004 are shown by same-build byte comparison, not against a pre-feature binary.)
