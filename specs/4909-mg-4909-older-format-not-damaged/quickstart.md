# Quickstart: MG-4909

Build the targets `mg_qt_tests`, `mg_core_tests` and `midigenesis_ws` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4909|workspace_health"
```

Expected: `backlog.mg_4909.ac01` to `ac04` and the health check pass.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4909-p1-health-older-is-damage` | ac01_older_format_not_damaged |
| `4909-p2-validate-older-is-damage` | ac01_older_format_not_damaged |
| `4909-p3-older-never-checked` | ac03_damaged_still_exits_five |
| `4909-p4-newer-is-damage` | ac04_newer_format_refused |

The contract is in [contracts/older-format.md](contracts/older-format.md).
