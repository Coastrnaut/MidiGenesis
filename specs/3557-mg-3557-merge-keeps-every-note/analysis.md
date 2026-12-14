# Specification Analysis Report: MG-3557

Run on 2026-12-13 over spec.md, plan.md, the contract and tasks.md, before any code.

| ID | Category | Severity | Location(s) | Summary | Resolution |
|----|----------|----------|-------------|---------|------------|
| A1 | Underspecification | HIGH | contract, answer "take base" | The base always has the track, but the table could be read as if base may lack it | The contract's table says which version is chosen; a whole-track conflict needs the track in the base (data-model.md). No change |
| A2 | Coverage | MEDIUM | tasks T004, T006 | "Take base" and the typed value were in one task only, but both directions need them | Both test tasks say "every answer"; the table below names the case |
| A3 | Consistency | MEDIUM | contract of MG-384 | The old contract still has the old line about removed tracks | The new contract names the line it replaces; the old folder belongs to a passed feature and stays |
| A4 | Underspecification | LOW | spec, Assumptions | Two versions that both add a track share one number | Out of scope, reported to the lead as a finding of its own |

| Requirement, half by half | Test (in `workspace_selective_merge_check.cpp`) | Task |
|---|---|---|
| FR-001 one question about the whole track | `checkOneQuestionPerTrack`, both directions | T001, T002 |
| FR-001 none about its single notes | `checkOneQuestionPerTrack`: one conflict in all | T001, T002 |
| FR-001 each kind of change counts | `checkOneQuestionPerTrack`: name, bend, changed, added, removed note | T001, T002 |
| FR-002 complete when it is there | `checkKeepingATrack`: renamed; one note changed | T004, T005 |
| FR-002 away when it is not | `checkBringingATrackBack`: keep current | T006, T007 |
| FR-003 the track with all notes, changed or not | `checkBringingATrackBack`: renamed; changed and added note | T006, T007 |
| FR-003 or no track at all | `checkKeepingATrack`: take incoming | T004, T005 |
| FR-004 as before the split | `checkKeepingATrack`, `checkBringingATrackBack`: take base | T004 to T007 |
| FR-004 typed value with the notes | `checkBringingATrackBack`: typed name; `checkKeepingATrack`: typed name, typed removal | T004 to T007 |
| FR-005 moved note is in the other track when the removal is taken | `checkKeepingATrack`: moved note, take incoming | T004, T005 |
| FR-005 and in the old track when the old track is kept | `checkKeepingATrack`: moved note, keep current | T004, T005 |
| FR-005 not lost, unless the other track goes too | `checkKeepingATrack`: two removed tracks | T004, T005 |
| FR-006 bends, sound, mark, engine record come | `checkBringingATrackBack` | T006, T007 |
| FR-006 and go | `checkKeepingATrack`: take incoming | T004, T007 |
| FR-007 no other note replaced or removed | `checkBringingATrackBack`: numbers in use | T006, T007 |
| FR-007 new number, both named | `checkBringingATrackBack`: `renumbered` | T006, T007 |
| FR-008 locked music stays | `checkKeepingATrack`: locked note, take incoming refused | T004, T002 |
| FR-008 only keep current is offered | `checkKeepingATrack`: one option | T004, T002 |
| FR-009 same bytes without such a question | the rule table and the 300 pairs of `checkOracle` (unchanged expectations); hand trial old against new program | T010 |
| FR-009 the one new question | `checkOneQuestionPerTrack`: removed note | T001 |
| FR-010 number of notes in each version | `checkOneQuestionPerTrack`: the three texts | T001, T003 |
| SC-001 | both functions and the hand trial | T004, T006, T010 |
| SC-002 | `checkRemovedTracksAgainstOracle` | T008 |
| SC-003 | hand trial | T010 |

Constitution: no conflict. Requirements 10, criteria 3, tasks 11, coverage 100%, critical 0. Next: implement.

Convergence (2026-12-13), against the code: 10 requirements, 3 criteria, 11 tasks and the plan checked. Three findings, now T012 to T014:
a note that the changing version had moved to another track still raised a question of its own (FR-001), no test covered it, and the plan
said that the tests were written before the code, which was not so. FR-005 names this case now. Tests: `checkKeepingATrack` and
`checkBringingATrackBack`, "moved out before". Rows of the table that name tests were compared with the written tests.

Second look after T012 to T014: nothing open except T011 (the test run).

## Amendment 001 (2026-12-13)

Written after the second reader found five cases. Order: amendment, tests, code. Converge, against the code: 5 requirements, the plan and
the constitution checked. Two findings, T015 and T016: a note that only moved out of a removed track outside the merged bars was still
lost, and A-005 did not name locked music that nobody changed. Both done. The table "Tests for each half" of the amendment was compared
with the written tests; no row is missing. Open: T011 and A106 (the test run).

Known limit: the answers are tried one at a time. Two answers that fit alone and change locked music together are still refused with
`ws.merge.locked`, and nothing is written.

Amendment 002 (2026-12-13), order as before: amendment, tests, code. Compared with the code: 3 requirements, nothing open except the test
run (B104). Its table of tests matches the written tests.
