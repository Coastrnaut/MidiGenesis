# Quickstart: MG-3012

1. Build `mg_core_tests` (agent preset, through the build token).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg3012\.|candidate_flow|candidate_store"`.
3. Expected: each planted case answers its code and a reason with nothing stored; Apply refuses with the same code; an
   applicable candidate answers yes and then applies once.
