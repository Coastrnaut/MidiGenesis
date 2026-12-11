# Quickstart: validating MG-1164

1. Before any edit: `ctest --preset <p> -N` for each affected preset, sorted into `evidence/<p>.before.txt`.
2. After: the same into `.after.txt`; every diff count is 0.
3. `ctest --preset windows-msvc-release-governance-docs` runs the governance and docs tests with no pattern typed.
4. `governance.no_regex_test_selection` passes; its negative companion fails on each planted file.
5. A gate with `-DGATE_TEST_REGEX=x` stops and names `GATE_TEST_LIST` and `GATE_TEST_LABEL`.
