# MG-2739 acceptance trace (R8-466)

| AC | Ask | Where it is met |
|----|-----|-----------------|
| AC-1 | portability guard and a no-Python-tooling guard with reasoned exceptions | portability: `governance.r6_tooling_portable` and `_selftest` (MG-868, tests/repo_check/batches/r6-292.cmake); no-Python guard: `governance.r6_no_python_tooling` and `_selftest` (MG-869, r6-293.cmake); reasoned exceptions: every allowlist entry carries a reason, checked by the `allowlist-well-formed` self-test case (unique paths, non-empty reasons, known successors), each ALLOWED line prints its reason; this feature adds the missing piece, `[deleted-returned]`, so the exceptions (whole allowed folders) cannot shelter a deleted script |
| AC-2 | mg_repo_check subcommands, mg_ledger, gate preset and cmake -P drivers | owned by other features (r8_covered R-IDEA-31321): MG-836..865 (mg_repo_check batches), MG-870/MG-873 (mg_ledger), MG-838..842 (gate preset, cmake/gate.cmake), MG-869 T016/T017 (cmake -P drivers); no new work here |
| AC-3 | no-Python check and registration are one governance contract | r8_covered R-IDEA-6156: the check and its two registrations (r6-293.cmake) are one contract, unchanged; `governance.r6_repo_check_batch_parity` holds the registration to its parity record |
| AC-4 | the two one-off scripts: deleted, not moved; only absence from scripts/ was asserted | `[deleted-returned]` now asserts absence everywhere (self-test cases `deleted-returned-eng-support`, `-docs-lab`, `-allowed-tests`, `-letter-case`, `-look-alike`); disposition in disposition.md |
