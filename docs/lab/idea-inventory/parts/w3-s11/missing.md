# W3 slice 11: missing and partly done ideas, by theme

Pin f91f77541. 38 of 40 files read in full (eight earlier Q9-Q11 versions read via line-by-line diffs against their
read later versions); the two T2 analysis files are deferred as outcome-bearing.

## Editing a song and hearing whether the edit fits

- R-IDEA-11129 (missing, dup-of R-IDEA-8011): a continuity measure for scoped edits (pitch-class overlap, seam jump,
  copy guard). Nothing tells a musician or a study whether an edited span joins its neighbours; no id or code exists.
- R-IDEA-11130 (missing, dup-of R-IDEA-7120): a groove-similarity companion so drum-only edits get a continuity
  reading too.
- R-IDEA-11111 (missing): the hard range gate checks a track against its role default, not the instrument it plays
  (a trumpet lead is gated as synth lead 36-96). A musician who picks a real instrument can get wrong range refusals.
- R-IDEA-11132 (missing, dup-of R-IDEA-8013/8014): a paid planner route that gets the same declared context as the
  native generator and returns a transaction under the same locks. No id covers it.

## Generating with a model and knowing what to expect

- R-IDEA-11127 (missing, dup-of R-IDEA-7392/12037): test whether the local Qwen path repeats its output under fixed
  settings. The paper says it is untested, and no test or entry exists.
- R-IDEA-11104 (missing): record time to first byte and connection setup apart from total request time. Today the
  only latency includes a fresh connection per request, so slowness cannot be traced.
- R-IDEA-11128 (missing): add the optional songwriter-guide line that tool access by itself is not enough and that
  tool output should be checked against the guards. The manuscript has it; the guide does not.

## Study records and checks

- R-IDEA-11106 (partly done): two study400 scripts lack the self-blob check and every script lets a failed
  subprocess call crash without a clear message.
- R-IDEA-11109 (partly done): the red-team command pack is written, but no dry-run record of it exists yet (RP-203
  pending).
- R-IDEA-11113 (partly done): the brief grammar defines "role present in a section" as a note-on inside its bars,
  but the product gate has no per-section presence check, so a missing part is not reported the same way.
- R-IDEA-11118 (partly done): the Q10 lineage oracle has 45 case folders, but MG-1149 is pending, so it has not run on the study build.
- R-IDEA-11136 (partly done, dup-of R-IDEA-8019): the MG-1106 and S-6 golden cases are still in research files, not
  pinned test fixtures.
