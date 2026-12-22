# Quickstart: MG-3847

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_batch_stop mg_studio_tests`
2. Test: `ctest --preset agent-ninja-release -R "^(test_batch_stop|test_batch_control|backlog\.cap_0044\..*)$"` (offscreen, loopback stand-in only).
3. Expect: Stop sends one cancel and no submission; the record is `cancelled` with each request marked; Alt+W works; the planted resend is reported.
