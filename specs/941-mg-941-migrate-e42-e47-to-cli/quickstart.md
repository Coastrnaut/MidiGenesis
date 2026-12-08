# Quickstart: validate the E42 and E47 migration (MG-941)

Prerequisites: as MG-940 (MG-907, MG-909, M1's shared entry files merged; slot built through the build token). No step
reads out/r6-holdout or its backup; only the mock provider is used.

1. `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E42` and `--entry E47`: constants census
   matches the old scripts.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e4(2|7)$" --timeout 900`: pinned, refusal, override,
   key-presence, missing-key and raise-class tests, and the old/new comparison (E42 class I and P, E47 D and P).
3. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e4(2|7)_failing_verdict$"`: each passes only because
   the planted failing verdict fails the wrapped check.
4. `ctest --preset agent-ninja-release -R "^research\.r6_e4(2|7)$"`: old tests on the exported oracle.
5. `freeze --check` prints OK; read equivalence/e42.md and e47.md: 0 fields different, allowed classes only, every old
   silent default classed with its emitter citation.
