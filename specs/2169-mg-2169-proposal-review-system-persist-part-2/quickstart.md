# Quickstart

1. Build `mg_core_tests`.
2. Run (deferred to the final test run): `ctest -R "backlog\.cap_0534|r6_studio_proposal_accept"`.
3. By hand: `studio proposals accept ID --base OLD --project DIR --merge-stale --dry-run --json`, then without `--dry-run`.
