# Quickstart: MG-4961

Build `mg_qt_tests`, `mg_core_tests` and `mg_studio_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4961|mg_4909|mg_4911|mg_4947|dry_run|test_ws_cli|workspace_migration"
```

Expected: `backlog.mg_4961.ac01_damaged_not_upgraded`, `ac02_export_copy_removed`, `ac03_journal_stays`, `ac04_export_around_damage`,
`ac05_rollback_journal_healed` and `ac06_write_protected_exported` pass and the others stay green.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4961-p1-damaged-is-upgraded` | ac01_damaged_not_upgraded |
| `4961-p2-older-not-exported` | ac01_damaged_not_upgraded |
| `4961-p3-copy-stays` | ac02_export_copy_removed |
| `4961-p4-copy-in-the-song` | ac02_export_copy_removed |
| `4961-p5-checked-while-writing` | ac03_journal_stays, and `backlog.mg_4947.ac03_journal_stays` |
| `4961-p6-no-writing-way` | ac05_rollback_journal_healed |
| `4961-p7-copy-of-the-copy` | ac04_export_around_damage |
| `4961-p8-copy-stays-protected` | ac06_write_protected_exported |

SC-003, by hand: fill an older song to 1 GB and time the first `midigenesis_ws backup`.

The contract is in [contracts/refusal-and-export.md](contracts/refusal-and-export.md).
