# Quickstart: validate the E51, E48 and E49 migration (MG-940)

Prerequisites: MG-907, MG-909 and M1's shared entry files on main and merged into the branch; the slot built with the
agent Ninja preset through the build token. No step reads out/r6-holdout or its backup; no provider is enabled.

1. `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E51` (and E48, E49): the constants census
   matches the old scripts (equivalence/e51.md, e48.md, e49.md tables).
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(51|48|49)$" --timeout 900`: pinned tests, refusals,
   overrides, key presence, missing-key and raise-class cases, and the old/new equivalence on D/S/P planted roots.
3. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(51|48|49)_failing_verdict$"`: each passes only
   because the planted failing verdict makes the wrapped equivalence check fail (`WILL_FAIL`).
4. `ctest --preset agent-ninja-release -R "^research\.r6_e(51|48|49)$"`: the old tests on the exported oracle (load
   path only changed).
5. The freeze check named on main (`freeze --check`) prints OK.
6. Read the three equivalence reports: 0 fields different, inputs D (E51) and S (E48, E49) plus P only, every old silent
   default classed required or optional with its emitter citation.
