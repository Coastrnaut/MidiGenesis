# Quickstart: MG-1102

Build (slot root, through the build token): `cmake --build --preset agent-ninja-release --target mg_oracle_lock
mg_oracle_smf mg_oracle_theory`.

Run one case by hand:
`build/windows-msvc-ninja/Release/mg_oracle_lock score --base tests/oracles/lock/contract/mid/b0.mid --output
tests/oracles/lock/contract/mid/g02.mid --case tests/oracles/lock/contract/expected.json --id G02`
Expected: `P_num` 7, `P_den` 8, `D_lock` 2, `R_scope` 4, `E` 6, `acceptable` false.

Run the contract (through the test token): `ctest --preset agent-ninja-release -R "^oracle\.lock_contract$"`.
Expected last line: `oracle lock contract: 21/21 S-6 groups, G22 1/1, 30/30 planted values rejected, 5/5 mutations
caught; product: not run (MG-1045)`.
