# Quickstart: MG-1407

1. Build `mg_core_tests` through the build token.
2. `ctest --preset agent-ninja-release -R "^(core\.diagnostic\.stable_id_and_name|core\.r6_mgl_grammar_fuzz)"` passes.
3. The check prints the (code, name) pair found at both seeds and the case numbers that differ.
