# Quickstart: MG-3523

1. Build Release (agent preset) and run `ctest --preset agent-ninja-release -R "parallel_roles|context_stale|role_schedule|full_song|concurrent_realis"`.
2. Expected: `core.parallel_roles_standalone` prints `parallel_roles_check: OK`; its share cases check
   - first shares 4/3/3 for 10 calls over 3 jobs, and the move of a 1-of-4 job's rest (3) as 2 to the first and 1 to the
     second job not ended (5 and 4);
   - a refusal over the job's share with code `budget.role_share` and 0 mock sends;
   - a refusal over the total with the existing code;
   - totals never above the limits; first + in - out = final; final shares sum to the limit;
   - with shares off: the same digest and no `role_shares` block.
No network and no provider are used.
