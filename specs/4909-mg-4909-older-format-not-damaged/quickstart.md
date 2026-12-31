# Quickstart: MG-4909

Build the targets `mg_qt_tests`, `mg_core_tests`, `mg_studio_tests` and `midigenesis_ws` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4909|workspace_health"
```

Expected: `backlog.mg_4909.ac01` to `ac10` and the health check pass.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4909r-p1-health-older-is-damage` | ac01_older_format_not_damaged |
| `4909r-p2-validate-older-is-damage` | ac01_older_format_not_damaged |
| `4909r-p3-older-never-checked` | ac03_damaged_still_exits_five |
| `4909r-p4-newer-is-damage` | ac04_newer_format_refused |
| `4909r-p5-retry-answer-lost` | ac05_protected_folder |
| `4909r-p6-no-repeat` | ac06_upgraded_meanwhile |
| `4909r-p7-busy-is-damage` | ac07_could_not_be_checked |
| `4909r-p8-records-not-checked` | ac09_records_are_checked |
| `4909r-p9-no-read-transaction` | ac06_upgraded_meanwhile |
| `4909r-p10-findings-dropped` | ac03_damaged_still_exits_five |
| `4909r-p11-studio-busy-is-damage` | ac10_studio_busy_not_damaged |
| `4909r-p12-export-not-named` | ac09_records_are_checked |

User path with the real program: build a copy of an older song, run `midigenesis_ws validate DIR` and `midigenesis_ws health DIR`, then
`midigenesis_ws backup DIR` and `validate` again; expected exit codes 0, 0, 0, 0.

The contract is in [contracts/older-format.md](contracts/older-format.md).
