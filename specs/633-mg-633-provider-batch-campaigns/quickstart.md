# Quickstart: MG-633 Provider batch campaigns

Run in the slot (Release + Qt-free core; no Debug):

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "^core\.batch_campaign$" --output-on-failure
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "^core\.batch_campaign$" --output-on-failure
```

Expected: `batch_campaign_check: OK` plus a printed demonstration table (mock providers):

- uninterrupted: 4 briefs done, claude calls 12, qwen calls 12, ledger completed 24;
- each interruption point: calls and charges before and after resume; before-send and after-result totals equal the
  uninterrupted ones; after-send shows one uncertain step held (no resend) until the person's retry;
- the view's reservation list and per-lane totals.

All providers are `ai::ScriptedModelProvider` style mocks (isMock true); no model is contacted.
