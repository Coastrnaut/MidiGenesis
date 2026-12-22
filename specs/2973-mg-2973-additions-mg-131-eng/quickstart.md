# Quickstart: MG-2973

Build `mg_qt_tests midigenesis` through the build token, reconfigure after CMake edits, then
`ctest --preset agent-ninja-release -R "^(test_mg2973_av_alignment|cli[.]mg2973_batch_av|test_visual|cli[.]batch|cli[.]av_package)$"`.
Expected: all pass; `cli.batch` and `test_visual` unchanged.
