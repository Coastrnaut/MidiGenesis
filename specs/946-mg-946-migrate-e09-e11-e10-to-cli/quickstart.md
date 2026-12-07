# Quickstart: validate the E09, E11 and E10 migration (MG-946)

Prerequisites: MG-907, MG-909 and M1's shared entry files on main and merged into the branch; for E11 also chores C28
and C29; the slot built with the agent Ninja preset through the build token. No step reads out/r6-holdout or its
backup; no provider is enabled; no registered entry runs on registered inputs.

1. `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E09` (and E11, E10): the constants census
   matches the old scripts (equivalence/e09.md, e11.md, e10.md tables); E10's ARMS show 1, 24, 24, 24 evaluations.
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(09|11|10)$" --timeout 900`: pinned tests (seed list,
   four rankers per pool, arm budgets), refusals, overrides, key presence, missing-key (incl. C29) and raise-class
   cases, the prompt_attributes guard, and the old/new comparison on S (E09, E11), D (E10) and P planted roots.
3. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e(09|11|10)_failing_verdict$"`: each passes only
   because the planted failing verdict makes the wrapped equivalence check fail (`WILL_FAIL`).
4. `ctest --preset agent-ninja-release -R "^research\.r6_e(09|11|10)$"`: the old tests on the exported oracles (load
   path only changed).
5. The freeze check named on main (`freeze --check`) prints OK.
6. Read the three equivalence reports: 0 fields different, inputs S/D plus P only, every old silent default classed
   required or optional with its emitter citation, E11's oracle revision containing C28 and C29, no estimate quoted.
