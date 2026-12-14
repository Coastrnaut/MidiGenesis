# Specification Analysis Report: MG-1633

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| A1 | Ambiguity | MEDIUM | spec FR-002 | "Finds nothing new" had no reference; the part's own clashes with the hook would always have blocked the offer | Fixed in the spec at the plan step: compared with the current song and the part as first proposed |
| U1 | Underspecification | LOW | spec Edge Cases | The read-only case is not a window test (needs a second holder of the project) | T006 covers the code; stated in the report |

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-005, FR-006, SC-001, SC-004 | T004, T005 |
| FR-002, SC-003 | T002, T003, T006, T007 |
| FR-003, SC-002 | T002, T003, T004, T005 |
| FR-004, FR-008 | T004, T005 |
| FR-007 | T004, T006, T007 |
| FR-009 | T003 |

Constitution issues: none. Unmapped tasks: none. Requirements 9, success criteria 4, tasks 9, coverage 100%, critical 0,
open findings 0.

## Coverage of every MUST, 2026-12-13

K = `stale_reapply_check` (tests/workspace/stale_edit/stale_reapply_check.cpp); P = `staleEditPreparedAgain`, N = `noOfferWhenOverlapping` in
tests/gui/test_develop_idea_task_path.cpp. Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 still refused / nothing applied by itself | P, N: `out_of_date`, K: `ws.service.stale` / P: same token and number of versions |
| FR-002 chords, key, meter, tempo, sections, own tracks, hook tracks | K `refusals`, one case each; N hook note, chord |
| FR-002 track gone / locked / same role added | K `refusals`: the three last cases / "My bass"; N "own bass" |
| FR-002 new clash / clash of the first part / clash of the current song | K `clashes` / K `clashes` / written (T015) |
| FR-002 writable | written (T014) |
| FR-003 only staged / current song with the same notes | P, K `storedOnlyByTheCaller` / K `sameNotesOnTheCurrentSong`, P |
| FR-004 tracks and bars, added and removed, both versions, nothing changes | P: scope line and status text, each part |
| FR-005 only by Accept / same checks | P: versions / P: a second edit refuses the prepared part too; K: old token refused |
| FR-006 both numbers in the text / within the first 80 characters | P / written (T016) |
| FR-007 the old way stays / names as shown | N: the button for a new proposal / K: track "Lead", "sections", "meter or tempo" |
| FR-008 keyboard / name equals the text | P: `press`, `reachedAndNamed` |
| FR-009 no format, code or version changed | by reading: no stored type is touched; K and P count the versions |

Three tasks added (T014 to T016).

Compiled on 2026-12-14 (build of cd4aae52f, exit 0): the tasks above are written and compiled, not run. Nothing missing.
