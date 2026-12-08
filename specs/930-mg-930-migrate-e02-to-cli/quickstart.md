# Quickstart: validate the E02 migration (MG-930)

Prerequisites: MG-909, MG-907, MG-918, MG-919, MG-920, MG-923 and the statistics features on main; slot built with
`agent-ninja-release` through the build token (CLAUDE.md slot rules).

1. Constants: `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E02 --json` lists every constant
   of [contracts/entry-e02.md](contracts/entry-e02.md) with the old value (census in the equivalence report).
2. New-code tests: `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e02$" --timeout 900` (pinned
   behaviours, the five refusals, extra/reordered calls, overrides cases, key presence, equivalence dry runs).
3. Old test against the oracle: `ctest --preset agent-ninja-release -R "^research\.r6_e02$"`.
4. Equivalence by hand (development only):
   `mg_evidence equiv run --entry E02 --old-rev <oracle> --inputs dev --bin build/windows-msvc-ninja/Release
   --out <work> --seeds <dev seeds>` then `mg_evidence equiv report <work>/comparison.json` -> every field identical.
5. `python -I scripts/experiments/freeze.py --check` (or its C++ successor) prints OK.

Never pass `--bin-root`, never point an input at tests/fixtures/r6/main as a D input, out/r6-holdout or its backup.

## Evidence notes

- Oracle revision: d95a6d4e2ac5d345d15d1d5f59b1ad2ebd55faf7 (main before the M1 rewrites; CMake variable
  `MG_R7_ORACLE_M1_REV`, fixture `evidence.r7_oracle_e02`; `research.r6_e02`, `research.r6_e02_dry_run` and
  `research.r7_helpers` load the old module from `MG_R7_ORACLE`).
- `research.r7_equiv_e02` (tests/r6/e02/test_e02_entry.py) passed: S (3 development songs x seeds 11, 12) equiv compare
  identical with 0 different fields, the five run files and 15 ablated plans byte-identical, the call log equal to the
  old calls plus the declared `mgl ablate`, `analyze form-score` and `lab perturb` calls; class I 120/120 ablated plans
  and 24/24 segmentations equal the oracle; P failure records, condition 10 (three planted missing keys -> exit 5),
  condition 5 (sidecar mode outside the nine modes: old KeyError and new exit 5 both not_run), describe census and
  overrides, real captures under tests/evidence/entries/e02/real/ (condition 9).
- Record: docs/lab/engineering/rounds/round7/equivalence/e02.md.
- Reversible decisions: the T009, T012, T013, T016 and T017 tests live in the Python harness
  tests/r6/e02/test_e02_entry.py instead of test_entries.cpp and equiv_entry.cmake (as accepted for E59); only
  MAX_UNITS is overridable; the S comparison needs no override.
