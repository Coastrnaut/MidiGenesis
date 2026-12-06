# Quickstart: validate MG-870

Prerequisite: Release build of mg_ledger and mg_repo_check (`cmake --build --preset windows-msvc-release --target
mg_ledger mg_repo_check`), full git history.

1. Scripts gone: `git ls-files scripts/ledger.py scripts/feature_evidence.py tests/ledger_cpp/fixed_now.py
   tests/ledger_cpp/writer_form.py "tests/scripts/test_ledger*.py" tests/scripts/test_round2_audit.py
   tests/scripts/test_round6_amend_sequence.py` prints nothing.
2. Commands: `mg_ledger summary` prints `current:`, `states:` and `real-validation:` lines; `mg_ledger validate`
   prints `ledger valid`.
3. Named tests: `ctest --preset windows-msvc-release -R "^(governance\.r6_no_python_tooling|governance\.r6_no_python_tooling_selftest|governance\.ledger_validator|governance\.ledger_wording|governance\.round2_audit|governance\.r6_ledger_cpp_.*|governance\.r6_mg_ledger_commands)$"`
   passes.
4. Legacy names: `ctest --preset windows-msvc-release -R "^governance\.(ledger_extend_negative|ledger_extend_round5_negative|ledger_extend_round6|round6_amend_sequence|round6_bootstrap|r6_ledger_lint)$"` passes.
5. Names: `ctest --preset windows-msvc-release -N` compared with the base list shows one added name
   (`governance.r6_mg_ledger_commands`) and none removed.
6. Harness negative: `governance.r6_ledger_cpp_negative` passes (the planted perturbation fails the compare).
7. Full suite: `ctest --preset windows-msvc-release --timeout 900` after the final merge of main.
