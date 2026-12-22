# MG-2628: acceptance items covered by existing evidence (named, not rebuilt)

The ledger row marks AC-3..AC-5 as covered by earlier work; this feature names them and adds no claim.

| AC | Covered by (ledger marker) | Where it is tested |
|----|----------------------------|--------------------|
| AC-3 raw MIDI import/export identity or report | RR10-0007 | MIDI import reports of `mgl decompile FILE.mid` (`cli.mgl_import`, `cli.mgl_lint_summary_mg1723`) and the MG-665 overlap check |
| AC-4 per-track event multiset, routing projections, warning multiplicity, original names | codex-wave-027:41 | `mgl.r6_decompile_overlap_lossless` (lossless projection, lane names and owners, one overlap note naming every lane) |
| AC-5 MIDI export and re-import with tempo and metre maps | R-IDEA-30804 | `RoundtripProjection` tempos and meters (include/midigenesis/mgl/decompiler.h), used by the same check; this feature adds the MIDI-route step and the pickup tempo/meter comparison |

AC-1 (residual) and AC-2 are built by this feature: the MIDI-route step and `backlog.r8_355.ac02`.
