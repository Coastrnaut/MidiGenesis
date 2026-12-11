# rr-s10: missing and partly-done ideas

Slice rr-s10 (re-read of docs/lab/paper/reviews.md, scope.md, search-design.md, seed-literature.md,
technical-report.md at pin f91f77541). Rows are in ideas.tsv; most are dup-of earlier rows, cited there.

## Generation (what the musician gets from a brief)

- R-IDEA-31001 (partly done): 14 of 20 role profiles can run; harmony, percussion, counterpoint, expression and genre
  specialists never run. Either run them or retire them so the role list matches what runs.
- R-IDEA-31015 (partly done): a 60-second brief gave 20 bars. A plan-duration warning exists; no auto-fit and no
  duration report on the finished song.
- R-IDEA-31016 (partly done): the repair turn now sends hints and a lint report, but not the rejected plan, and the
  product's own acceptance rate is unmeasured (E50 pending).
- R-IDEA-31017 (partly done): local plans cut off by reasoning; only an off switch exists, no budget rule or
  announcement.
- R-IDEA-31020 (partly done): truncation now warns, but the drum energy dead zone remains and effective levels are not
  told to the plan author.
- R-IDEA-31021 (partly done): chord awareness for lead engines is opt-in only.
- R-IDEA-31023 (missing): cross-section theme reuse (theme_reuse) and measurement at other unit_bars values.
- R-IDEA-31033 (partly done): album palette and signature unchecked, one arc template, no cross-song link command.
- R-IDEA-31034 (partly done): other generator files still use runtime-library maths, so bytes can differ by runtime.
- R-IDEA-31045 (partly done): no section-level controller automation; articulation not measured.
- R-IDEA-31009 (missing): model-written THEME/MOTIF literals are not screened for memorised melodies.
- R-IDEA-31036 (missing): local Qwen repeatability is untested.

## Editing and recovery

- R-IDEA-31003 (partly done): named MCP edit operations exist; reference-based commits on the workspace CLI and
  studio were not confirmed.
- R-IDEA-31010 (partly done): engine version is stored per revision, but there is no per-note authorship and no
  tamper evidence.
- R-IDEA-31026 (partly done): revision rounds run in compose, but the reviser still reseeds toward the song's own
  median instead of fixing a sound check.

## Export

- R-IDEA-31005 (partly done): overlaps are now reported and kept on decompile, but engines still emit same-pitch
  overlaps.
- R-IDEA-31008 (missing): no AI-involvement mark in MIDI or MusicXML exports.
- R-IDEA-31046 (partly done): no scripted DAW import check of exports; section markers and history do not reach a DAW.

## Provider and records

- R-IDEA-31029 (partly done): capabilities are declared, not probed.
- R-IDEA-31030 (partly done): sampling parameters, weights checksum and runtime version are not recorded per call.

## Evaluation and research

- R-IDEA-31047 (partly done): no long-range structure or novelty measure.
- R-IDEA-31049 (partly done): notes-only key estimate exists; its accuracy is unmeasured.
- R-IDEA-31053 (partly done): RQ01 partly run; RQ04 and matched RQ11 not run.
- R-IDEA-31054 (missing): constrained decoding and pre-LLM language comparisons not done.
- R-IDEA-31056 (partly done): artifact gaps (identifier, manifest generator, timeout field, unlogged analyze runs).
- R-IDEA-31060 (partly done): CLEAN-05 navigation and CLEAN-12 link checks remain.
