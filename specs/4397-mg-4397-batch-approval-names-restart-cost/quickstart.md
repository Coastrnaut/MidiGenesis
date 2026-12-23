# Quickstart: The approval of a batch names what a restart costs (MG-4397)

The test route and a stand-in only; nothing is sent to a provider.

```powershell
ctest --preset agent-ninja-release -R "^(cli\.factory_ask|test_factory_ask|test_factory_panel)$"
```

Expected: all pass. The planted faults: `planted-4397-text-missing.patch` (the text is empty), `planted-4397-restart-sends-failed.patch` (a start
sends failed songs again) and `planted-4397-text-in-plan.patch` (the text enters the plan); each fails exactly the rows about it.
