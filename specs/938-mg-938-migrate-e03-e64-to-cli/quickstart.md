# Quickstart: validate the E03 and E64 migration (MG-938)

Prerequisites: MG-907 and MG-909 on main and merged into the branch; the slot built with the agent Ninja preset
through the build token.

1. `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E03` and `--entry E64`: the constants census
   matches the old scripts (equivalence/e03.md, e64.md tables).
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e0(3|64)$" --timeout 900`: pinned tests, refusals,
   overrides, key presence, and the old/new equivalence on D/S/P planted roots.
3. `ctest --preset agent-ninja-release -R "^research\.r6_e0(3|64)$"`: the old tests on the exported oracle (load path
   only changed).
4. `mg_evidence freeze --check` (or the C++ successor named on main) prints OK.
5. Read docs/lab/engineering/rounds/round7/equivalence/e03.md and e64.md: 0 fields different, inputs D/S/P only.
