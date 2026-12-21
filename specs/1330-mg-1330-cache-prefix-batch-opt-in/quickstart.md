# Quickstart: MG-1330

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests` and `mg_evidence`, then run:

```powershell
ctest --preset agent-ninja-release -R "^backlog\.cap_0044\."
```

Expected: six tests pass (AC-1 to AC-4 and the companions `ac01_cache_setting` and `ac01_batch_offer_control`). Nothing contacts a provider.

Fail checks (record the result in analysis.md): remove one step, build, see the named test fail, restore, see it pass.

| Step removed | Test that must fail |
|---|---|
| opt-in check, then the limit check, in the batch decision | `backlog.cap_0044.ac01_cache_prompt_prefix_offer_batch_rout` |
| the counter in the provider window | `backlog.cap_0044.ac02_an_uncached_equivalent_booked_counte` |
| adding the batch to the counter | `backlog.cap_0044.ac03_uncached_equivalent_allowance_is_a_d` |
| the cache-write columns in the usage row | `backlog.cap_0044.ac04_study_logs_cache_write_tokens_per_re` |
