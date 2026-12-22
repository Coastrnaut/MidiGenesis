# Quickstart: MG-3485

Build mg_core_tests through the build token, then run `ctest --preset agent-ninja-release -R "^backlog\.mg3485\."`.
Expected: ac01 (identical pair empty; three lists named) and ac02 (7 planted edits, each in its own list only) pass.
