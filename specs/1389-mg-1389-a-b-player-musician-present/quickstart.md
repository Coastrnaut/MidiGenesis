# Quickstart: MG-1389

Build (slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_studio_tests`

Test:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0099\.|gui\.ab_audition\.)"`

Expected: ac01 and ac02 print `ab_player_text_check: OK ...`; the planted modes print `OK planted (... caught ...)`;
the QTest slot passes with QT_QPA_PLATFORM=offscreen.
