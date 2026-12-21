# Quickstart: MG-3775

Build `mg_studio_tests`, then:
`ctest --preset agent-ninja-release -R "^gui\.ai_song_flow\.(reopen_shows_plan|accept_plan_value_parity)$"`
Expected: both pass; the first lists both sections with a state after reopening and the mock is not called again; the
second matches the CLI rule for none, tempo, metre and both.
