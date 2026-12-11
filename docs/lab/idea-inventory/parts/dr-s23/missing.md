# dr-s23 missing and partly-done ideas

Slice: six docs/lab/research-review-audit files, read directly at f91f77541, all now read in full. The four RC1 files
were finished after the closeout fill (bd38525d0): midi-tooluse-evidence.md from 69, midi-tooluse-traces.md from 19,
rc1-disclosure-register.md from 474 and rc1-supplement-block-checks.md from 434. No result value was copied. The
REV-04 files hold paper v1 X8 counts, not RC1 results.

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

## Added after the fill (R-IDEA-42352..42381)
- R-IDEA-42353 (missing): cost comparisons per finished song, not per attempt (add to the RP-190 analysis plan).
- R-IDEA-42354 (missing): aisong per-role tool-turn option on main (backlog.md:108, no id).
- R-IDEA-42355 (missing): role output limit is a code literal; make it an option (backlog.md:107, no id).
- R-IDEA-42357 (partly done): role tools cannot change notes in aisong; read the tool arm as commentary-level.
- R-IDEA-42359 (missing): protocol command files should name run ids and folders per stage.
- R-IDEA-42360 (missing): per-request reservation journal and one worst-case estimator (backlog.md:110, no id).
- R-IDEA-42361 (missing): driver liveness by own PID or image path, never by process name.
- R-IDEA-42362 (missing): each offline attempt into its own new folder.
- R-IDEA-42363 (missing): operator log records real concurrency and prints no outcomes.
- R-IDEA-42364 (missing): split large run bundles into hashed parts with a sidecar.
- R-IDEA-42368 (missing): refuse under-clustered designs at registration.
- R-IDEA-42369 (missing): analysis errors carry message and input line (backlog.md:109, no id).
- R-IDEA-42373 (partly done): song-level form check against a brief table (MG-678 checks plans only).
- R-IDEA-42374 (missing): merge the aisong tools-off option from the reserve branch into main.
- R-IDEA-42375 (missing): long-path failure in the archive writer's parity test; no id.
- R-IDEA-42376 (missing): driver end lines print planned and launched counts.
- R-IDEA-42377 (missing): a status reader that never prints outcome fields.
- R-IDEA-42378 (partly done): per-role offline-fallback flag and an all-model-written flag (MG-1141 counts only).
- R-IDEA-42379 (partly done): analysis-only rerun mode on recorded calls into a new folder.
- R-IDEA-42380 (partly done): a block-check command (tallies from logs, delta equals wire).
- R-IDEA-42381 (missing): spend-total prints the reserve share on every build.
