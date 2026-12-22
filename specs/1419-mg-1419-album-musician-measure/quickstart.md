# Quickstart: MG-1419

Build (slot root, through the token):
`cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_ws`

Test:
`ctest --preset agent-ninja-release -R "^cli\.studio\.album_(finding_located|arc_identical_tie)$"`

Expected: `album_g146_check: OK findings` and `album_g146_check: OK tie`. See contracts/studio-album-findings.md.
