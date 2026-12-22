# Quickstart: MG-2215

Build (slot root, through the token):

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests

Run:

    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0574\.ac01_bound_stdin_request_read|core\.r6_studio_request_read|core\.r6_studio_envelope)$"

Expected: all pass. `backlog.cap_0574.ac01_bound_stdin_request_read` passes for both `command` and `studio`;
with the read reverted to read-to-end-of-input it never returns and fails on its 120 s timeout.
See [contracts/request-read.md](contracts/request-read.md) for the codes.
