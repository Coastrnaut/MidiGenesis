# Quickstart: MG-3375

1. Build `mg_core_tests` (Release, -j 5, build token).
2. `ctest -N -R "<regex from plan.md>"`, then the regex through the test token.
3. Expected: `chord_fit_span_check: OK`; the adherence fixtures unchanged; each planted fault prints its FAIL line.
4. Regenerate the command catalog golden; `governance.r6_studio_catalog_docs` passes.
