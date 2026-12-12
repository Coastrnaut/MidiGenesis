# Quickstart: validating MG-1163

1. `ctest --preset windows-msvc-release -R "^governance\.test_audit_complete$"` passes: planted missing, duplicate,
   empty-column, unsigned (with `yes`) and unknown-tier-id cases fail by name; the complete signed planted table passes;
   the real table matches the build's census (see [contract](contracts/test-audit.md)).
2. Regeneration stability: run `--write` twice on the same census; `git diff tests/test-audit.tsv` is empty.
3. `mg_repo_check test-audit --slowest --census <census> --limit 20` lists the slowest rows first.
4. `ctest -R "^governance\.(r8_test_census|r8_dispositions|r8_repo_check_list)$"` still pass.
