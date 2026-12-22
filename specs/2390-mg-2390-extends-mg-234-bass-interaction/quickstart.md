# Quickstart: MG-2390
Build `mg_qt_tests` through the build token, then
`ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.r8_117\.|test_bass_interaction$)"`.
Expected: both backlog tests pass; the existing MG-234 suite still passes (fingerprints unchanged).
