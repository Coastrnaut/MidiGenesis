# Analysis before the code (2026-12-13)

| ID | Category | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| U1 | Underspecified | MEDIUM | spec FR-006, data-model | When the other version brings remembered numbers of its own, the merged song gets them, although nobody added a track this time | Counts as an addition of the earlier merge; said here and in the data model |
| I1 | Inconsistent | LOW | tasks T001, spec "Region lock" | Locks of the other version are not merged, so nobody sees a lock follow a number | T001 looks at the changed version directly |
| C1 | Coverage | LOW | spec SC-003 | A fingerprint of an older program cannot be in a test | Hand trial T018; the rule table and the 300 pairs of MG-384 stay unchanged |

No duplicates, no open placeholders, no conflict with the constitution.

## A test for each half of each requirement

| Requirement, half | Test | Task |
|---|---|---|
| FR-001 two tracks, all notes, no question | `checkBothAddedATrack` | T004 |
| FR-001 bends and controllers | `checkBothAddedATrack` | T004 |
| FR-001 sound and mark | `checkBothAddedATrack` | T004 |
| FR-001 engine record, without and with plans | `checkBothAddedATrack` | T004 |
| FR-002 track here, note there | `checkTrackMeetsNote` | T005 |
| FR-002 note here, track there | `checkTrackMeetsNote` | T005 |
| FR-003 the current version keeps its numbers | `checkBothAddedATrack`, `checkAdditionsAgainstOracle` | T004, T009 |
| FR-003 the result names old and new number | `checkBothAddedATrack` | T004 |
| FR-004 mark, record, lock, notes follow | `checkNewNumbersAreFollowed` | T001 |
| FR-004 chosen tracks mean the other version | `checkAddedTrackOfAPartialMerge` | T008 |
| FR-005 lowest free channel | `checkChannelsOfAddedTracks` | T006 |
| FR-005 none free | `checkChannelsOfAddedTracks` | T006 |
| FR-005 drums and older tracks keep theirs | `checkChannelsOfAddedTracks` | T006 |
| FR-006 same bytes | `checkOneSidedAdditionsStayAsTheyWere` (expected song built by hand); hand trial | T007, T018 |
| FR-007 added before the split | `checkSameTrackInBoth` | T011 |
| FR-007 equal in everything | `checkSameTrackInBoth` | T011 |
| FR-007 one difference: two tracks | `checkSameTrackInBoth` | T011 |
| FR-008 remembered with the version, also what was left out | `checkMergeAgain`, `checkRememberedNumbersText` | T013, T002 |
| FR-008 found in the same direction | `checkMergeAgain` | T013 |
| FR-008 found in the other direction | `checkMergeAgain` | T013 |
| FR-009 candidate as a whole | `workspace_candidate_promotion_check.cpp`, `checkClashOfARenumberedNote` | T015 |
| FR-009 candidate in part | `selective_acceptance_check.cpp`, `checkSelectionAfterAnEarlierMerge` | T015 |
| Edge: added note in locked music | `checkTrackMeetsNote` | T005 |
| SC-001 | `checkBothAddedATrack`, hand trial | T004, T018 |
| SC-002 | `checkAdditionsAgainstOracle` | T009 |
| SC-003 | hand trial | T018 |

Requirements 9, criteria 3, tasks 20, coverage 100%, critical 0. Next: tests, then code.
