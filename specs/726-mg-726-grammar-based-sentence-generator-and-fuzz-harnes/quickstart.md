# Quickstart: MG-726

From the slot root (build token, Ninja, Release):

1. Build: `cmake --build --preset agent-ninja-release` (through cmake/build_token.cmake).
2. Count: `ctest --preset agent-ninja-release -N -R "^(core\.r6_mgl_grammar_fuzz|core\.r6_mgl_grammar_fuzz_coverage|core\.r6_mgl_grammar_fuzz_planted)"` gives Total Tests: 3.
3. Run them: expected `r6_mgl_grammar_fuzz_check: OK`, `..._coverage_check: OK`, `..._planted_check: OK`; the coverage
   test prints production and alternative coverage 1.0 at k = 50 and the case count; the fuzz test prints per-class
   label hits; the planted test prints the planted alternative and the finding.
4. The sample report: `mg_core_tests r6_mgl_grammar_fuzz_coverage_check --sample` prints a k = 2 report
   (tests/r6/mgl/fuzz/report-sample.json is that output).
