# Quickstart: MG-4911

Build `mg_qt_tests`, `mg_core_tests`, `midigenesis_ws` and `midigenesis_ws_mcp` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4911|legacy_import"
```

Expected: `backlog.mg_4911.ac01_upgrade_is_named` and the import check pass.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4911-p1-upgrade-silent` | backlog.mg_4911.ac01_upgrade_is_named |
| `4911-p2-tempo-called-lost` | the legacy import core check |
| `4911-p3-text-tempo-silent` | the legacy import core check |

The contract is in [contracts/upgrade-note.md](contracts/upgrade-note.md).
