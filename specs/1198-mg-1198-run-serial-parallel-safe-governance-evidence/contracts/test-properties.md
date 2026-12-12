# Contract: registered test properties after MG-1198

1. The set of registered test names equals the set before, plus governance.r8_serial_locks_b.
2. For each converted test (spec table): RUN_SERIAL absent or false, and RESOURCE_LOCK contains its lock (none for governance.r6_premerge_freshness and evidence.r7_endpoint_poller).
3. evidence.r6_fz01_freeze_tools and evidence.r7_run_entry: RUN_SERIAL TRUE.
4. Every other test: RUN_SERIAL and RESOURCE_LOCK unchanged; no other property of any test changes.
5. governance.r8_serial_locks_b prints `serial_locks_b: OK (<n> checked, <k> skipped)` on the real listing and fails on the planted listing.
