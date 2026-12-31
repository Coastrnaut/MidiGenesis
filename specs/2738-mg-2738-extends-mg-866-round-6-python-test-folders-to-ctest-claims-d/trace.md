# MG-2738 acceptance trace (R8-465)

| AC | Clause | Owner | Where it is met |
|----|--------|-------|-----------------|
| AC-1 | retire the Round 3-5 migration audits and the R1/R2 frozen-history checks | MG-867 | record docs/lab/engineering/rounds/round6/retired-checks.md, outputs under .autonomy/evidence/MG-867/retired/; its test `governance.r6_retired_checks_recorded` was retired at cf1b87619f (`mg_repo_check retired-checks` still runs by hand) |
| AC-1 | port the Round 6 audit | MG-867 | `mg_repo_check round6-migration`, by hand; its test `governance.round6_migration` was retired at cf1b87619f |
| AC-1 | tooling guards | MG-868, MG-869 | `governance.r6_tooling_portable` (+_selftest), `governance.r6_no_python_tooling` (+_selftest); MG-2739 adds `[deleted-returned]` |
| AC-2 | final verdict and checksum preservation | MG-867 | retired-checks.md table (verdict, exit, output sha256, script blob); parity record r6-291.json |
| AC-2 | tooling guard | MG-868/869 | parity records r6-292.json, r6-293.json |
| AC-2 | test-folder parity | MG-866 | records mg-866-{claims,runs,seal}.json; the comparison with the registrations (`governance.r6_repo_check_batch_parity`) was retired at cf1b87619f |
| AC-3 | every retired negative harness keeps its failure reason | MG-2738 | `backlog.mg_2738.sc001_real_records_covered` on the committed records and `backlog.mg_2738.ac01_negative_needs_a_reason` on planted ones: batch-parity negative-coverage rule for MG-866 records (tools/repo_check/checks/batch_parity.cpp); self-test cases negative-coverage-clean, -input-error-clean, -missing, -selftest-only, -no-reason, -other-feature-clean; studio-cli named exception with evidence |

The three concerns stay apart: retired checks are recorded once and never rerun (MG-867); the guards scan the live
tree (MG-868/869); the parity records compare old and new verdicts of ported checks (MG-866).
