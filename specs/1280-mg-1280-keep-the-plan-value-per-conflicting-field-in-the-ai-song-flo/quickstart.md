# Quickstart (MG-1280)

Build: `cmake --build --preset agent-ninja-release -j 8` (build token, below normal).

Run: `ctest --preset agent-ninja-release -R "^test_plan_value_choice$|^test_ai_song_flow$|^core\.ai_song_flow$" -j 8 --timeout 900`

Expected: offscreen QTest passes: a scripted plan with tempo 92 and metre 3/4 against a brief of 120 and 4/4 shows two
unchecked choices; ticking tempo and approving adopts tempo 92 with metre 4/4, and the adoption record holds
tempo plan_accepted/accept_plan_value and meter brief_kept/default; approving with no tick keeps both brief values.
