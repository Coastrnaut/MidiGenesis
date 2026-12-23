# Quickstart: MG-1354 (validation only; planted folders and mock adapters, no provider)

Build through the build token (CLAUDE.md), targets `mg_evidence` and `test_real_validation_bench_replay`, then:

```powershell
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0068\.|test_real_validation_bench_replay$)"
```

Qt test: set `QT_QPA_PLATFORM=offscreen`.

| Case | Input | Expected |
|---|---|---|
| ac01 | planted `local` run (served model "m-x"), planted `claude` run, planted mock run | local cells `endpoint_claim_unverified`, claude `provider_reported`, mock `mock`; `model_verified` false everywhere; the report text contains no "model verified: yes" |
| ac02 | 4 cells × 1.000000 USD, one with `replayed_requests` 2; an old-format copy without the field; a copy with a duplicate row | `usd_total` 3.000000, `usd_replayed_excluded` 1.000000; old copy: 4 unknown, total 4.000000; duplicate: exit 7 `duplicate_cell` |
| writer | mock bench with `--checkpoint`, run, remove `cells.jsonl`, run again | first rows `replayed_requests` 0; second rows `replayed_requests` = `requests` |
