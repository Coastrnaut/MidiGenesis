# Quickstart: MG-2394

1. Build `mg_core_tests` (build token, `--target`).
2. `ctest --preset agent-ninja-release -R "^(backlog\.r8_121\.ac01|core\.arrangement_templates)$"`.
3. Expect: for the planted funk song and each of the five form templates the preview's second line is the kept line,
   and the alternative's preset is "funk".
