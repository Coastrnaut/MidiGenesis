# Quickstart: MG-4850

Build as in [MG-4852's quickstart](../4852-mg-4852-factory-stop-certain/quickstart.md), then:

```text
ctest --preset agent-ninja-release -R "^(test_mg4850_batch_again|test_mg4850_close_batch|test_mg4852_stop_is_certain|test_factory_ask|test_factory_panel|cli\.factory_ask.*)$"
```

Expected: all pass. Each slot counts the songs that a stand-in route started. Contract: [contracts/batch-window.md](contracts/batch-window.md).
