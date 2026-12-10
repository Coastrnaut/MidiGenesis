# Quickstart: MG-1037

From the slot root, through the token wrappers (r8-agent-common.md):

1. Build: `cmake --build --preset agent-ninja-release --target mg_oracle_smf -j 8`.
2. Contract: `ctest --preset agent-ninja-release -R "^oracle\.smf_contract$" --timeout 900`; expect
   `smf contract: N/N cases, P/P planted rejected, ... 0 bad offsets`.
3. Parity unchanged: `ctest ... -R "^governance\.(r6_oracle_smf_parity|oracle_independence)$"`; expect 23/23 and
   `real list clean, 3/3 planted cases detected`.
4. Manual: `mg_oracle_smf --tuples tests/oracles/fileformat/contract/mid/g14_plain.mid` prints the three G14 tuples.
