# Quickstart

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests`
2. Run: the same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R "^(test_text_scale|test_status_bar_settles)$"`.
   Expected: both pass. On c28f9b81f5 (test before code) `test_text_scale` fails at 150 %: 306 px needed, 22 px free.
3. By eye (a person): start the studio with an own profile, View > Text size > 225 %, make the window about 1280 pixels wide and save the song.
   Expected: "Saved version N." is whole; some status texts are gone and come back after ten seconds.
