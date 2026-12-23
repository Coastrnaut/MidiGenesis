# MG-4045: analysis of spec, plan and tasks

Read on 2026-12-22 after the code was written; the build and the tests are still open. Tests are in `tests/gui/test_composer_session.cpp`.

| Requirement | Task | Test that meets it, or the gap |
|---|---|---|
| FR-001 | T002, T004, T005 | `refusedBriefOffersTheOpenPlan`: lock, title and button |
| FR-002 | T003, T004 | same test: 0 requests, 0 questions, song, listed session and its id as before |
| FR-003 | T004 | same test: one question, the locked track is that of the song. Gap: the question about a saved session is not tested through this button; it is the unchanged path of "Start from MGL plan" |
| FR-004 | T006 | `noOfferWithoutThePlanOfTheSong`: 6 cases, the end of the text |
| FR-005 | T007, T008 | `offerEndsWithTheSong`: edit, other song, start, changed plan text, refused edit |
| FR-006 | T005 | `refusedBriefOffersTheOpenPlan`: name, Tab, Space |
| FR-007 | all tests | classic song and song folder in each |
| SC-001 | T003 | one key, then the session |
| SC-002 | T003 | as FR-002 |
| SC-003 | T006 | as FR-004 |
| SC-004 | T010 | open: planted fault 4045a |

The person's way: the button of the session page, offscreen. Findings: region locks that cannot be read were not in T006 (added); T007 did not name the
message (added).
