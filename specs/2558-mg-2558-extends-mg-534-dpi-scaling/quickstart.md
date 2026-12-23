# Quickstart: MG-2558

Build `mg_studio_tests` through the build token, then run through the test token:
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.r8_285\.|^test_dpi_scaling"`.
Expected: all pass; each log names its scale; ac03 prints the 12 clicks with the expected and the selected note.
