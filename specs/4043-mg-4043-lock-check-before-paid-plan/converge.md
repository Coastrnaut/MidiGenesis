# MG-4043: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/ai_song_flow.cpp:187` (standInPlanText(base)), `src/gui/composer_session.cpp:264` (QString ComposerSessionService::lockInTheWayOf): the session's own compile | `tests/gui/test_ai_song_flow.cpp:494` (lockedSongIsNotAsked); the other way round, a lock that the plan keeps: `tests/gui/test_ai_song_flow.cpp:546` (lockThatThePlanKeepsIsAsked) | met |
| FR-002 | the check stands before the connection is asked for | `lockedSongIsNotAsked`: calls, connections and stored requests unchanged; the lock and "Unlock it" in the text. The budget is reserved behind the connection, which was not asked for | met |
| FR-003 | the fallback is cleared, the earlier plan is not touched | `lockedSongIsNotAsked`: no fallback, no offline button; the new brief is stored; the earlier plan is still in review | met |
| FR-004 | `src/gui/ai_song_flow.cpp:431` (Not approved: the plan cannot keep) | `tests/gui/test_ai_song_flow.cpp:564` (lockSetDuringTheRequest): the number of stored events is the same, no adopted plan | met |
| FR-005 | the refusal returns with the plan in review | `lockSetDuringTheRequest`: step, attempt and chosen roles kept; approved after unlocking, one request in all | met |
| FR-006 | without a lock neither check runs further than the first question | `lockThatThePlanKeepsIsAsked`: the digest of the request with a lock equals the one without. The records are written by code that did not change (read) | met |
| FR-007 | the stand-in plan is made by the built-in planner | `tests/core_standalone/ai_song_flow_check.cpp:123` (standInPlanText(planDraftFromBrief(slow))): made without a provider, the store has no new event | met |
| SC-001 | as FR-002 | `lockedSongIsNotAsked`, five kinds | met |
| SC-002 | as FR-004, FR-005 | `lockSetDuringTheRequest`, five kinds, with an AI plan and a built-in one | met |
| SC-003 | as FR-006 | `lockThatThePlanKeepsIsAsked` | met |
| SC-004 | none, it is about the tests | planted fault 4043a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md | met |
| SC-005 | none, it is about the tests | planted fault 4043b in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4043-results.md | met |
| AC-1 | as FR-002 | `lockedSongIsNotAsked` | met |
| AC-2 | as FR-004, FR-005 | `lockSetDuringTheRequest` | met |

The page exists only over a song folder. A classic song is asked through the session service, at the end of `lockedSongIsNotAsked`.
