# Quickstart: MG-4822

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` and `midigenesis_ws`, then:

`ctest --preset agent-ninja-release -R "^(backlog\.mg_4822\.|core\.r6_studio_role_run|cli\.r6_studio_roles|core\.budget|test_budget_http|test_ai_song_flow)"`

Expected: all pass; what each shows is in [the contract](contracts/call-limit-and-wait.md). By hand:
`midigenesis_ws studio role run bass_specialist --task "..." --provider mock:FILE --max-turns 2 --project DIR --json` and read `call_limit`.
