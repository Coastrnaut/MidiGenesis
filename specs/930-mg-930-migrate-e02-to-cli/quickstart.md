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

(filled at implementation: test counts, verdict counts, oracle revision)
