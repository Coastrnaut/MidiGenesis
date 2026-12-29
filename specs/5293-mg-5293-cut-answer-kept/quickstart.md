# Quickstart: MG-5293

Prerequisites: MG-5292 is on the branch; a configured Ninja build tree that the lead names; builds through the build token at `-j 5`, tests through
the test token at `-j 8 --timeout 900`; `QT_QPA_PLATFORM=offscreen`. Stand-in models only.

0. Adapters: `ctest -R "streaming_claude|response_isolation|llm"`. Expected: the words of a declined, cut or denied answer are in `refusedText`.
1. Build `mg_core_tests`, `mg_studio_tests`, `mg_qt_tests` and the command line's test target.
2. Core: `ctest -R "llm_song_plan|plan_continuation|refused_plan|role_tool_loop_resume"`. Expected: each case of [data-model.md](data-model.md) keeps
   exactly the text named there; a part that the checks refuse is in no record; the status and code are today's; with the switch off the records are the same bytes as before.
3. Window: `ctest -R "test_cut_answer_kept|test_unstored_paid_answer|test_ai_song_flow|test_composer_session|test_mg4765_resume_model"`. Expected: the text
   of each failed plan opens with "Show refused plan", also after the song is opened again; "Check again" with a completed text gives a plan and 0
   requests; a role's unused answer is in the Session tab's box; no file of the song folder holds the marker word of a denied answer.
4. Command line: `ctest -R "song_flow"` stays green unchanged ("not kept in the song").
5. Red first: the window cases on the branch without this feature's sources, before the change.
6. The plants of plan.md are patches. They run only after the owner's own yes.
