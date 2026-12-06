# Contract: seam metrics API (MG-756)

Reader contract (frozen definitions): docs/lab/engineering/rounds/round6/contracts/seam-metrics.md.

Header `include/midigenesis/analysis/seam_metrics.h`, namespace `mg::analysis`, Qt-free, no I/O:

| function | result |
|---|---|
| `seamMetricIds()` | the six ids in registry order: seam.pitch_jump, seam.density_step, seam.harmonic_continuity, seam.cadence_at_boundary, seam.closing_long_note, seam.closing_tonic |
| `seamReport(const Composition&)` | `SeamReport` (data-model.md) |
| `seamReportToJson(const SeamReport&)` | canonical JSON, schema `mg.seam_report/1` |

Registry: family `seam`, six Descriptor specs appended after family `song`; `computeFamilyMetrics(c, "seam")` returns
the six values. CLI: `midigenesis analyze FILE --all` adds `seams` = `seamReportToJson`; exit codes unchanged (0 ok,
2 usage, 3 io, 4 parse). Generators (src/generators) never include this header or call these functions.
