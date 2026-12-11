# dr-s23 missing and partly-done ideas

Slice: six docs/lab/research-review-audit files, read directly at f91f77541. Four are partial: midi-tooluse-evidence.md
(1-68), midi-tooluse-traces.md (1-18), rc1-disclosure-register.md (1-473) and rc1-supplement-block-checks.md (1-433).
Each stops at the first RC1 paid-run outcome line; the rest is deferred until fill. Both REV-04 files were read in full.
They hold paper v1 X8 counts, not RC1 results, and no value was copied.

## Tool use and generation routes
- R-IDEA-42300 (partly done): fullsong takes `--tool-turns` only on the GEN route. MG-1133 adds a bound on every arm.
- R-IDEA-42303 (partly done): non-GEN tool-loop runs do not record the list of tools offered.
- R-IDEA-42321 (partly done): a "tools" arm means tools were offered. No report yet gives the share of cells that
  called a tool (FB-037, research closeout).
- R-IDEA-42346 (partly done): the bench harness repair content (full hints, two turns) does not match the product's
  (codes only, one turn). There is no product-matched repair mode.
- R-IDEA-42347 (missing): grammar-constrained decoding for MGL plans. Constrained decoding is used only for JSON.
- R-IDEA-42329 (partly done): prose briefs naming a genre fall back silently. The genre part waits on E65 (FB-032).
- R-IDEA-42328 (partly done): MG-1111 adds the album record. The album motif-link measure is not placed in Round 8.

## Measurement validity (what the metrics hear)
- R-IDEA-42307 (missing): one key per song, so local cadences in another key read as none.
- R-IDEA-42314 (missing): four metrics read the plan or chord map, not the notes, so note edits cannot move them.
- R-IDEA-42315 (missing): chord fit uses the onset chord only, and its 0.5 line is uncalibrated.
- R-IDEA-42320 (missing): the seam cadence rate counts HC like PAC. There are no subtype counts.
- R-IDEA-42324 (missing): metric "confidence" is a sample-size ramp, not reliability. It needs a name or a note.
- R-IDEA-42311 (partly done): MG-1105 fixes the energy_arc_fit and role_separation defaults. The leap_recovery 1.0
  and stepwise_ratio 0.0 defaults are not named.
- R-IDEA-42331 (partly done): E60 needs a workspace-level bound beside the case-level one.

## Export
- R-IDEA-42317 (partly done): SMF export drops the mode, chord map, motifs and planned energy, and changes overlaps and
  velocities. Only the metric side (not_estimable) is placed.
- R-IDEA-42326 (partly done): round trips are checked by project-written readers only. There is no third-party reader
  and no MusicXML check.

## Run provenance and runner tooling
- R-IDEA-42333 (partly done): the per-invocation binary hash exists only in shell wrappers outside the repository.
- R-IDEA-42334 (missing): registered runs cannot start at the freeze commit itself, because of where the record lives
  and the relative bin_root.
- R-IDEA-42335 (partly done): the refusal exit code is 7 for preflight refusals. The entry-check refusal path is not
  confirmed.
- R-IDEA-42336 (missing): there is no LF rule for evidence-build.json, so a CRLF checkout changes its bytes.
- R-IDEA-42327 (missing): the 100 ms outbound poll can miss short connections. There is no event-based trace.

## Paper evidence trail
- R-IDEA-42343 (partly done): counts quoted from raw files have no committed machine-generated source, and no checker
  enforces one.
- R-IDEA-42344 (missing): the taxonomy code table has no per-source or per-arm counts.
- R-IDEA-42350 (missing): if the lost record is ever restored, check it against the committed hashes first. This step
  is conditional.
- R-IDEA-42351 (partly done): the manuscript has M1-M5. The REV-04 rows in rev18-reconciliation.md are still open.

## Code documentation
- R-IDEA-42301 (missing): the role_tools.cpp:3 comment still claims an MG-375 benefit. It is a backlog chore with no id.
