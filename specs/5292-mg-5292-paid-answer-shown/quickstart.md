# Quickstart: MG-5292

Prerequisites: a configured Ninja build tree that the lead names; builds through the build token at `-j 5`, tests through the test token at
`-j 8 --timeout 900`; `QT_QPA_PLATFORM=offscreen`. Stand-in models only.

1. Build `mg_core_tests`, `mg_studio_tests` and `mg_qt_tests` (the target that holds the new window test).
2. Core: `ctest -R "role_tool_loop_resume|llm_song_plan|plan_continuation"`. Expected: the text of an unrecorded answer is handed on once with its
   role, also for a cut-off one; 0 further requests; `unstoredText` holds one part, both parts, or nothing, as in [data-model.md](data-model.md).
3. Window: `ctest -R "test_unstored_paid_answer|test_run_controls_stop_sends|test_ai_song_flow|test_unsaved_answer_kept|test_safe_questions|test_verb_reply_kept|test_ai_verbs_gui"`. The new test breaks the
   store with a rule in the song file (a second connection), as the older tests do. Expected for each tab: the box holds the stand-in's
   answer; Copy and Save give the same bytes; the next request and closing ask once; Go back sends and closes nothing; a saved answer
   isn't asked about; another branch, a new song, Undo and decisions about changes leave the box; a deleted answer
   doesn't come back; no file of the song folder or the settings folder holds the text.
4. Red first: the new tests' window cases on the sources of 87a1b92643 (the commit before the tests 317f50c6fc) (the texts and the missing box), before the change.
5. The plants of plan.md are patches. They run only after the owner's own yes.
