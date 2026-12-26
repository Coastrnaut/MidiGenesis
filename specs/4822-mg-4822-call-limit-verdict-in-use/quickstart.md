# Quickstart: MG-4822

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` and `midigenesis_ws`, then:

`ctest --preset agent-ninja-release -R "^(backlog\.mg_4822\.|core\.r6_studio_role_run|cli\.r6_studio_roles|backlog\.cap_0077\.|backlog\.cap_0079\.ac03|test_budget|test_provider_factory|test_ai_song_flow|test_composer_session|test_mg4443|test_api_verb_route)"`

Expected: all pass; what each shows is in [the contract](contracts/call-limit-and-wait.md). By hand:
`midigenesis_ws studio role run bass_specialist --task "..." --provider mock:FILE --max-turns 2 --project DIR --json` and read `call_limit`.
