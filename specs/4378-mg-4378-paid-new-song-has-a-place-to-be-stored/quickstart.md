# How to check it

By program (stand-ins only, no provider), from the slot root after a build of `mg_core_tests`, `mg_studio_tests` and the studio command:

    ctest --preset agent-ninja-release -R "^(core\.chart_project|core\.mg4378_.*|test_ai_answer_in_ai_song|core\.studio_song_flow.*|backlog\.mg_4378\.ac0[1-3])$"

The names of the song flow's tests are read from its CMake file at the build.

By hand, with a stand-in or the offline engine:

1. New song with AI (stand-in), apply the chart. Mark two bars, Regenerate: the answer waits in Approvals, the song sounds as before.
2. Approve: the bars change. Undo: the AI's notes are back.
3. Brief, plan, Approve plan and generate: every role's change waits in the Session tab.
4. In a terminal: `studio song create --brief B.json --input SONG --provider mock:S.json`: exit 7, the message names three ways on, `studio song status` shows no flow.
