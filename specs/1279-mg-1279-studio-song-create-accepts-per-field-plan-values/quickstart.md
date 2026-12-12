# Quickstart (MG-1279)

Build: `cmake --build --preset agent-ninja-release -j 8` (build token, below normal).

Run: `ctest --preset agent-ninja-release -R "^core\.studio_song_accept_plan_value$|^core\.r6_studio_song_flow$|^cli\.r6_studio_song$" -j 8 --timeout 900`

Expected: `studio_song_accept_plan_value_check: OK` after: tempo flag -> draft at the plan tempo and brief metre with
decisions recorded in the adoption event and flow record (read back after reopening); no flag -> brief values, both
`brief_kept`; `key` -> exit 2 naming key, no branch; both flags -> both plan values.
