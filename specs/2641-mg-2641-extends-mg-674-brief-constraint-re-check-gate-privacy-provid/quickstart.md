# Quickstart: MG-2641 part 1

Build `mg_core_tests` through the build token, then:

`ctest --preset agent-ninja-release -R "^backlog\.r8_368\.|^core\.studio_song_accept_plan_value$|^core\.r6_recheck_gate$"`

Expected: each prints its OK line; ac01 logs the planted declared-key rule being refused.
