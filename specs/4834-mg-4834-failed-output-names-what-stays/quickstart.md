# Quickstart: check a failed output

No provider is used. After a Release build of `mg_core_tests` and the studio command line:

```text
ctest --preset agent-ninja-release -R "mg_4834|chart_calibrate|offline_lane|song_flow|paid_answer|studio_song" -j 8
```

Expected: all pass. The texts are in [contracts/texts.md](contracts/texts.md).

| Scenario | Test |
|---|---|
| A song that was made is named; the files can be written later | `backlog.mg_4834.failed_output` |
| A place that can't be written: no draft, no request | `backlog.mg_4834.failed_output` |
| Several files: written, replaced, not written | `backlog.mg_4834.failed_output` |
| Calibration: a refused place replaces nothing | `cli.chart_calibrate` |

Planted faults: `C:/GIT/MidiGenesis-tmp/w-4802/plants/*-4834-*.patch`; each turns its test red and is taken back afterwards.
