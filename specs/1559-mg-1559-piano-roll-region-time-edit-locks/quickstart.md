# Quickstart: Time locks and edit locks

1. Build `mg_core_tests` and `mg_studio_tests` (agent Ninja Release, build token).
2. Run `ctest --preset agent-ninja-release -R "backlog.cap_0192.ac06|core.region_locks|test_region_lock_panel"`.
3. Expected: time lock refuses moves (inside and out), resizes, adds, deletes and accepts velocity and pitch changes;
   edit lock the reverse; each refusal text names the lock id, kind and reason; full locks unchanged. See
   [contracts/region-lock-aspect.md](contracts/region-lock-aspect.md).
