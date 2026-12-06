# Contract: seam metrics API (MG-756)

Reader contract (frozen definitions): docs/lab/engineering/rounds/round6/contracts/seam-metrics.md.

Header `include/midigenesis/analysis/seam_metrics.h`, namespace `mg::analysis`, Qt-free, no I/O:

| function | result |
|---|---|
| `seamMetricIds()` | the six ids in registry order: seam.pitch_jump, seam.density_step, seam.harmonic_continuity, seam.cadence_at_boundary, seam.closing_long_note, seam.closing_tonic |
| `seamReport(const Composition&)` | `SeamReport` (data-model.md) |
| `seamReportToJson(const SeamReport&)` | canonical JSON, schema `mg.seam_report/2` (adds cadence_theory and scored_notes) |
| `seamCadenceCounts(subtype)` | true for PAC, IAC, HC (value 1 of `seam.cadence_at_boundary`); false for PC, DC, none |

Registry: family `seam`, six Descriptor specs appended after family `song`; `computeFamilyMetrics(c, "seam")` returns
the six values. CLI: `midigenesis analyze FILE --all` adds `seams` = `seamReportToJson`; exit codes unchanged (0 ok,
2 usage, 3 io, 4 parse). Generators, the MGL compiler and CLI generation commands never include this header or call these functions, the
MG-753 cadence checker or the registry entry points (`governance.r6_seam_contract_frozen` held-out guard).
