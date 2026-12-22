# Quickstart: MG-1607

1. Build Release (slot). Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0222\.ac0[1235-7]_"`: six tests pass.
2. Run the area: `ctest --preset agent-ninja-release -R "^(backlog\.cap_0220|backlog\.cap_0593|backlog\.mg_3525|core\.musicxml|core\.audio|core\.util_|core\.r6_smf_plausibility|cli\.r6_smf_plausibility|cli\.studio|test_chunked_render)"`:
   all pass (registered names, checked against the CMake files).
