# Quickstart: MG-4228

```text
ctest --preset agent-ninja-release -R "^(cli\.factory_from_cell|cli\.factory_record|core\.factory_sent_brief)$"
```

Expected: 3 tests pass. The first one files a made-up cell with a stored brief, changes the brief and the list, and looks for written files.
Nothing is sent. The fields are in [data-model.md](data-model.md), the refusals in [contracts/cli.md](contracts/cli.md).
