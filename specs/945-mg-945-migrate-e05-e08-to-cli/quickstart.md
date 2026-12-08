# Quickstart: validate the E05 and E08 migration (MG-945)

Prerequisites: MG-907, MG-909 and M1's shared entry files on main and merged into the branch; the slot built with the
agent Ninja preset through the build token. No step reads out/r6-holdout or its backup; no provider is enabled; no
registered entry runs on registered inputs.

1. `build/windows-msvc-ninja/Release/mg_evidence entry describe --entry E05` (and E08): the constants census matches
   the old scripts (equivalence/e05.md, e08.md tables).
2. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e0(5|8)$" --timeout 900`: generator and script
   identity, no-resend, refusals, overrides, key presence, missing-key and raise-class cases, the E05 old/new
   comparison on S/P planted roots, the E08 simulated-store comparison and the E08 replay of a bounded real run.
3. `ctest --preset agent-ninja-release -R "^research\.r7_equiv_e0(5|8)_failing_verdict$"`: each passes only because the
   planted failing verdict makes the wrapped equivalence check fail (`WILL_FAIL`).
4. `ctest --preset agent-ninja-release -R "^research\.r6_e0(5|8)$"`: the old tests on the exported oracle (load path
   only changed).
5. The freeze check named on main (`freeze --check`) prints OK.
6. Read the two equivalence reports: 0 fields different, inputs S plus P only, every old silent default classed
   required or optional with its emitter citation, no S estimate quoted.
