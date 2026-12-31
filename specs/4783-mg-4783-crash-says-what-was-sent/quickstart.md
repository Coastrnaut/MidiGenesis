# Quickstart: MG-4783

Build `mg_studio_tests` and `mg_core_tests`, then:

`ctest --preset agent-ninja-release -R "^(backlog\.mg_4783\.|backlog\.mg_4765\.|core\.role_tool_loop_resume|test_composer_resume_run|test_session_workspace|test_mg4103)"`

Expected: all pass. Each `backlog.mg_4783.*` test starts a second studio process with a mock, ends it by force, opens the song in the studio window and
compares the text with [the contract](contracts/session-tab-text.md). By hand: start a run with a connected model, end the studio in the Task Manager during
the run, open the song, read the Session tab.
