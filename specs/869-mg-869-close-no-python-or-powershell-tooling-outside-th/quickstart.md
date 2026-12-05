# Quickstart: MG-869 (reduced)

1. `cmake --preset windows-msvc` then build mg_repo_check and mg_ledger (Release).
2. `ctest --preset windows-msvc-release -N -R "^(governance\.r6_no_python_tooling|governance\.r6_no_python_tooling_selftest)"` → Total Tests: 2.
3. `ctest --preset windows-msvc-release -R "^governance\.(r6_no_python_tooling|workspace_adr|r6_repo_check_batch_parity|r6_agent_slot_refusals|r6_premerge_freshness)"` → all pass.
4. Expected guard tail: `no python tooling: OK (...)` with PENDING lines for MG-866, MG-869b and MG-869c (port).
5. `git ls-files scripts` lists none of the eight deleted scripts; `scripts/README.md` exists.
