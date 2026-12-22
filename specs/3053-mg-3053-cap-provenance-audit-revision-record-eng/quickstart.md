# Quickstart: MG-3053

1. Build `mg_core_tests` through the build token (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^backlog\.mg3053\." --output-on-failure`
   Expected: `mg3053_compile_recall ac01: OK ...` (3 values read back, digest recomputed, no-source compile unchanged,
   changed byte reported, invalid values refused, played-neutral edits keep the digest, played edits change it).
3. Existing behaviour: `ctest -R "^core\.workspace_(plan_origin|revision_metadata)"` still passes.
4. Planted fault (tasks.md): the service skips writing `recall`: the test fails.
