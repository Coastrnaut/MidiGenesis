# Quickstart: MG-4947

Build `mg_qt_tests` and `mg_studio_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4947|mg4049|workspace_migration|workspace_sqlite|older_song"
```

Expected: `backlog.mg_4947.ac01` to `ac04` pass, and the upgrade tests stay green.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4947-p1-compared-afterwards` | ac01_altered_steps_change_nothing |
| `4947-p2-studio-file-check-only` | ac02_studio_refuses_altered_steps |
| `4947-p3-record-half-read` | ac04_unreadable_steps_are_damage |
| `4961-p5-checked-while-writing` | ac03_journal_stays |

The contract is in [contracts/refusal.md](contracts/refusal.md).
