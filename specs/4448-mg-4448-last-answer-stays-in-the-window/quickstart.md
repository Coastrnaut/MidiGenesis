# How to check it

    ctest --preset agent-ninja-release -R "^(core\.mg4448_unstored_answer|test_unstored_action_answer|core\.contextual_actions|core\.mg4400.*|test_context_ai_actions|test_studio_shutdown|backlog\.mg_4448\.ac0[1-4])$"

| Requirement | Test slot (`test_unstored_action_answer` if not named) | Planted fault that turns it red |
|---|---|---|
| FR-001, FR-002, SC-001 | onlyAnswerStaysAndIsStoredLater | the answer is dropped at the store error |
| FR-001 (refused) | refusedAnswerStaysToo | only usable answers are kept |
| FR-001, FR-003, SC-002 | thirdOfThreeStaysAndJoins | the late answer isn't listed |
| FR-003 | core: lateAnswerOnItsVersion, lateAfterTheOthersWereDecided, secondFailureStoresNoneTwice | stored on the newest version |
| FR-004, SC-004 | noNewRequestMeanwhile (the button, and a changed field) | the preview switches Create on |
| FR-005, SC-003 | closingTheWindowAsks, closingTheStudioAsks (button, Enter, Escape, free file) | Go back closes |
| FR-006 | request count of the stand-in and the song's version, in every slot | the retry calls the seam |
| FR-007 | noOtherFile (song folder and settings folder before and after) | the answer is written beside the song |
| FR-008 | the guide's text check | the paragraph is missing |
