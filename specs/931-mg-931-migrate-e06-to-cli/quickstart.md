# Quickstart: validate the E06 migration (MG-931)

Prerequisites: MG-909, MG-907, MG-922, MG-900 and the MG-930 entry command; slot built through the build token.

1. `mg_evidence entry describe --entry E06 --json`: constants census against the old script.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e06$" --timeout 900`.
3. `ctest --preset agent-ninja-release -R "^research\.r6_e06$"` (old test on the oracle export).
4. By hand: `mg_evidence equiv run --entry E06 --old-rev <oracle> --inputs synthetic --bin build/windows-msvc-ninja/Release
   --out <work>` with the synthetic planted root; `mg_evidence equiv report` shows every field identical.
5. `freeze --check` OK.

Never use tests/fixtures/r6/main songs as run inputs, never `--bin-root`, never out/r6-holdout or its backup.

## Evidence notes

- Oracle revision: b59717922eafeddffc0bb2407eb0f0a47bf8763d (main before the E06 rewrite; `MG_R7_ORACLE_M9_REV` in
  tests/evidence/entries/m9/CMakeLists.txt, fixture `evidence.r7_oracle_e06`).
- The equivalence, failure paths, census, pinned behaviours and source check run in tests/r6/r7/equiv_e06.py
  (registered from tests/evidence/entries/m9/CMakeLists.txt as `research.r7_equiv_e06`, label research, timeout 1800
  because it starts the real workspace and MCP binaries for the S pairs; WILL_FAIL twin `_failing_verdict`), as accepted
  for E17 and E59, instead of equiv_entry.cmake and test_entries.cpp.
- Real captures: tests/evidence/entries/m9/real (sha256 manifest), written by `equiv_e06.py --capture` on the slot build;
  listed as not_regenerated in tests/r6/r7/regeneration.json.
- Results on the slot build: research.r7_equiv_e06 211/211 checks, research.r7_equiv_e06_failing_verdict,
  research.r6_e06 and evidence.r7_oracle_e06 pass; `freeze.py --check` frozen: OK.
- Report: docs/lab/engineering/rounds/round7/equivalence/e06.md.
- Tests after the final main merge: targeted (cycle-time rule 2), not the full Release suite.
