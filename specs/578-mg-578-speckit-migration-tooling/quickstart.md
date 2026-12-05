# Quickstart: MG-578 migration audit

Prerequisites: a full-history clone (revisions `2aa68f9` and `de63700` present), Python 3.10+, `git` on PATH.

1. Live audit: `python -I scripts/round3_migration_check.py check` → ends with `round3 migration: OK`, exit 0.
2. Negative tests: `python -I tests/scripts/test_round3_migration.py` → all tests pass (each plants one defect in an in-memory or temp copy and expects a `FAIL:` naming the ID).
3. Through CTest after configuring: `ctest --preset windows-msvc-release -R governance.round3_migration` → both entries pass.
4. Confirm read-only: `git status --short .autonomy/ledger.json docs/round3/ledger-append.json` → no output.

See [contracts/cli.md](contracts/cli.md) for options and output, [data-model.md](data-model.md) for the comparison rules.
