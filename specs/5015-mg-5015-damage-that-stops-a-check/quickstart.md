# Quickstart: MG-5015

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`, `midigenesis_ws` and `midigenesis_studio` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_5015|mg_4909|mg_4961|mg4049|backup|restore|workspace_health|test_ws_cli"
```

Expected: `backlog.mg_5015.ac01`, `ac02` and `ac03` and the core checks of backup and restore pass, and the others stay green.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red tests |
|---|---|
| `5015-p1-check-error-again` (the fault of before) | ac01 |
| `5015-p2-strict-check-softened` | ac01 |
| `5015-p3-stopped-change-is-permission` (the fault of before) | ac02, ac03 |
| `5015-p4-studio-does-not-heal` | ac03 |
| `5015-p5-backup-ignores-check` | the core backup check |
| `5015-p6-restore-ignores-check` | the core backup and restore checks |

The contract is in [contracts/song-check.md](contracts/song-check.md).
