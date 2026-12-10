# Quickstart: MG-1083b

From the slot root, through the tokens:

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b
   cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests: same wrapper with `-DPOOL=test` and `ctest --preset agent-ninja-release -R
   "^^governance\.(r6_deviation_^|r6_runner_refuses_unvalidated_method^|r8_python_census)" -j 8 --timeout 900`.

Expected: `r6_deviation_planted: OK checks=N`, `r6_deviation_report: OK checks=N`,
`r6_runner_refuses_unvalidated_method: OK checks=N`, `python census: OK (...)`.
Evidence: evidence/*.assertion-map.md, evidence/side-by-side.txt, evidence/mutation-log.txt.

## Run record (2026-12-10)

Targeted run (evidence/targeted.txt, 403 tests incl. fixtures, `^(governance|docs)\.` and `^evidence\.r7_runner`):
399 passed; failed only governance.r6_evidence_build_record, r8_dispositions, r8_spec_readers, r8_loc_census (all on the
brief's known-failure list). The three converted tests, r8_python_census(_selftest), r6_no_python_tooling(_selftest),
r6_claim_table_rules_frozen and evidence.r7_runner_failure_standins passed. Mutation run: evidence/mutation-log.txt, 18/18
cases agree.
