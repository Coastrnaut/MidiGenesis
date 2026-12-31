# Quickstart: operator spend views (MG-1338)

Agent checks only: planted song stores, spend files, journals, key-ring ledgers and run folders; mock providers; zero
outbound connections; 0 USD. Reading the views on real paid-run data is operator work.

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_core_tests studio_budget_duplicate_role_check test_real_validation_spend_held midigenesis_studio_core
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "<the targeted regex at the top of tasks.md>"
```

| Test | Planted input | Expected |
|------|---------------|----------|
| ac01 (alias) | MG-3080 planted audits (`ac1`) | every cell equals the key; a mock run costs 0 USD |
| ac05 (alias) | MG-3080 audit through the shipped host (`host`) | the export has the cost block; unknown costs only as upper bound or unbounded |
| ac03 | song with role budgets `lead_composer` and `Lead_Composer`, and one without a pair | one `studio.budget.duplicate_role` on the first session, none on the second; planted skip caught |
| ac04 | share spend file with 2 held and 1 settled request, journal with one settle, ring ledger with extra reserve | two held rows with resolutions `journal_settled` and `awaiting_result`; ring unattributed amount; aggregate-only plant caught |
| ac02 (split, MG-4019) | run folder: 4 attempts, 3 songs, 2 accepted, 1 on the cli route | per attempted = total/3, per accepted = total/2, cli attempt kept; latency as the key |
