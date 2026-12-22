# Analysis: MG-4063 (2026-12-22, slot 5)

Read spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/abc-tune-end.md, the constitution, and for the
fault src/mgl/abc_reader.cpp:177-202 (an empty row is skipped at :189 after the comment is stripped at :188, so the tune
never ends) and tests/cli/mgl_import.cmake (a refused import exits 4, line 45).

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|---|---|---|---|---|---|
| U1 | Underspecification | LOW | tasks.md T005 | "the import refusal code" is not a number | the existing refusal exits 4 (tests/cli/mgl_import.cmake:45); T005 uses 4 |
| C1 | Coverage | LOW | spec Edge Cases (field-like text, `%%` after the end) | no case of T003 has a `T:` line or a `%%` line after the end | add both to T003 (d) |

No CRITICAL, HIGH or MEDIUM finding. No constitution conflict (mg_core change, offline, no Qt, no copied music).

## Coverage

| Item | Task(s) | Notes |
|---|---|---|
| FR-001 first empty line after K: ends the tune; a tune with no music refused | T002, T003 (a) (b) (e) | CRLF in (b) |
| FR-002 text lines counted and named with the first line | T002, T003 (a) (d), T004 | wording from the contract |
| FR-003 `X:` after the end refused, nothing written | T002, T005 | |
| FR-004 comment-only line does not end the tune | T002, T003 (c) | |
| FR-005 imports without text unchanged | T001, T004 (same plan text), T008 (cli.mgl_import, note_import_check rerun) | |
| FR-006 user reference | T007 | |
| FR-007 offline, user's-way test, planted `text-as-notes` | T003 (f), T004, T006, T008 | |
| SC-001 0 extra notes, 1 note | T003 (a), T004 (notes=5) | |
| SC-002 same plan text for existing inputs | T001, T008 | |
| SC-003 2 of 2 multi-tune refused, nothing written | T005 | |
| SC-004 planted fault refused | T003 (f), T004, T008 (product fault) | |
| US1/1 | T003 (a), T004 | |
| US1/2 | T004 | |
| US1/3 | T003 (c) | |
| US2/1 | T005 | |
| US2/2 | T005 | |
| Edge: empty line in the header | T002 (state rule: header unchanged) | no own case; header empty lines exist in no input (LOW, folded into C1's case list) |
| Edge: white space only, several lines, trailing empty lines | T003 (b) (d) | |
| Edge: field-like text, `%%` after the end | T002 | C1 |
| Edge: empty line straight after K: | T003 (e) | |

Metrics: 7 FR, 4 SC, 5 acceptance scenarios; 8 tasks; coverage 100% (every item has a task); 0 critical, 0 high,
2 low. U1 and C1 are folded into tasks.md in the next commit (wording of T003 and T005; no FR or SC changes).
