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
(filled at implementation)
