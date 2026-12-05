# Quickstart: MG-725

Prerequisite: a configured and built `windows-msvc-release` tree (Python 3.10+ on PATH for the governance checks).

```bash
# Frozen definitions (hash, sources, worked examples)
python -I scripts/experiments/validity.py theory check-definitions
# Regenerate every split in memory and compare with the manifest (self-test first)
python -I scripts/experiments/validity.py theory check --self-test
# Write the test split and key set to disk for an experiment (gitignored out/)
python -I scripts/experiments/validity.py theory generate --split test --out out/theory-fixtures
# The three named tests (expect Total Tests: 3, all passed)
ctest --preset windows-msvc-release -N -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"
ctest --preset windows-msvc-release -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)" --timeout 900
```

Expected: `theory definitions frozen: OK`, `theory fixtures manifest: OK`, `r6_theory_fixtures_load_check: OK`. A
changed definitions byte, a moved label or a rule without hard negatives makes the matching check fail and name it.
