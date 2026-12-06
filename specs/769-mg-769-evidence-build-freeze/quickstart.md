# Quickstart: Evidence build freeze

Prerequisites: every MG-769 ledger predecessor and MG-890, MG-891, MG-894, MG-895 passed and recorded on main; a build
slot with the feature branch and main merged into it right before the freeze (that main commit is the freeze commit).

1. Preconditions only:
   `python -I scripts/experiments/evidence.py build-freeze --check-only` -> outcome `preconditions_ok`.
2. Freeze (through the build token, foreground):
   `cmake -P cmake/build_token.cmake -- python -I scripts/experiments/evidence.py build-freeze`
   -> outcome `frozen`; `out/r6-evidence/<commit>/{release,core-release,fp-fast-probe}` exist in the main checkout;
   docs/lab/engineering/rounds/round6/evidence-build.json written.
3. Checks:
   `ctest --preset windows-msvc-release -R "^(governance\.r6_evidence_build_record|governance\.r6_evidence_build_after_products|governance\.r6_evidence_build_configurations)"`
   -> 3 tests, all pass, live parts report `ok` (not `pre_freeze`).
4. Runner smoke: a dry run of any entry with `--bin-root <main>/out/r6-evidence/<commit>` passes the build check.
5. Evidence: `.autonomy/evidence/MG-769/evidence-build-check.json` (commands, exit codes, log sha256, revision).

Before the freeze, step 3 passes with `pre_freeze` on the live parts and the planted self-tests running.
