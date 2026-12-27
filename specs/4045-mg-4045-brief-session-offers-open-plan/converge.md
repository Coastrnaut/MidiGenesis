# MG-4045: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4045-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/gui/composer_session.cpp:243` (if (seed.lockInTheWay) offer_ = planOfTheSong();) | `tests/gui/test_composer_session.cpp:774` (refusedBriefOffersTheOpenPlan): the message names the lock and the title, the button has the title (three titles, one with "&", one cut at 40 characters) | met |
| FR-002 | the offer is only kept in the window; `src/gui/composer_session.cpp:274` (ComposerSessionService::planOfTheSong() const) reads | `refusedBriefOffersTheOpenPlan`: 0 questions, 0 requests, same song, same listed session and the same id. The plan text and the brief are not compared; the code has no way to write them there | met |
| FR-003 | `src/gui/composer_session.cpp:295` (bool ComposerSessionService::startOfferedPlan): calls `startFromPlan`, the function of the plan panel's button | `refusedBriefOffersTheOpenPlan`: consent asked once, every request told of the lock. The question about a saved session with open changes is not tested through this button | met |
| FR-004 | the refusal text of MG-3947 when nothing is offered | `tests/gui/test_composer_session.cpp:836` (noOfferWithoutThePlanOfTheSong): 6 cases, begin and end of the text, no button. A refusal for another reason than a lock is not tested: the plan that is tried is fixed, so the window has no way to it | met |
| FR-005 | the comparison in the `changed` handler, `src/gui/composer_session.cpp:299` (Not started: the plan was changed after it was offered), `offer_.reset()` in each way to start | `tests/gui/test_composer_session.cpp:877` (offerEndsWithTheSong): edit, other song, start, changed plan text; a refused edit keeps it; the message names no button that is gone | met |
| FR-006 | `src/gui/composer_session.cpp:1375` (startOffered_->setAccessibleName(text)) | `refusedBriefOffersTheOpenPlan`: spoken name, the button takes the focus by Tab (its place in the order is not tested), Space | met |
| FR-007 | no branch on the kind of song | each of the three tests in a classic song and in a folder | met |
| SC-001 | as FR-003 | `refusedBriefOffersTheOpenPlan`: one key, then a session; the locked track is that of the song | met |
| SC-002 | as FR-002 | same test | met |
| SC-003 | as FR-004 | `noOfferWithoutThePlanOfTheSong`: the 4 cases and 2 more | met |
| SC-004 | none, it is about the tests | planted fault 4045a in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4045-results.md | met |
| AC-1 | as FR-001, FR-002 | `refusedBriefOffersTheOpenPlan` | met |
| AC-2 | as FR-004 | `noOfferWithoutThePlanOfTheSong` | met |
