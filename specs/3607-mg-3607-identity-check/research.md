# Research: MG-3607 chart identity check

Backfilled 2026-12-18 under the owner's 12-17 rule; it records the decisions the built feature follows. No code change.

## R1. What a manual edit may change (owner decisions 108, 111, 112, 114, 127, then 128)
- Decision: rules `mgchart-identity/2` (owner decision 128). Only `attacks` (event identity) and `denominators` (the
  scored metric set) decide the verdict; timing, anchors (hook, answer, quote and doubling rules), outside, controls,
  conductor and harmony (backing re-pitch, riffs) are computed and reported per lane and phrase under `report_only`.
- Rationale: decision 128 lifted the hook, register and timing rules for Music's revision work; event identity and the
  metric denominators are what keep a score comparable between parent and candidate.
- History: decisions 108 (contract A, rule 8C: no onset moves, per-phrase proof), 111 (backing half step in key and
  chord; missing harmony blocks), 112 (hook and answer interval sequences and doublings), 114 (15 ms onset nudge outside
  hook phrases) and 127 (riff contour, repeat consistency, octave) were blocking rules under `mgchart-identity/1`; their
  checks remain as reports.
- Alternatives: keep the /1 blocking set (rejected by decision 128); drop the reports (rejected: Music and research
  still read them).

## R2. Notes read through an independent decoder
- Decision: both sides are compared as exported MIDI read with the `mid-canon/1` decoder; chart text is compiled first.
- Rationale: a decoder that shares no code with the chart writer cannot hide a writer bug on both sides.
- Alternative: compare the chart texts (rejected: two texts can differ while the MIDI is equal, and the reverse).

## R3. `unknown` is never a pass
- Decision: an unknown required check, an anchor naming an event the parent lacks, or missing harmony data gives
  `unknown` (exit 7), never `pass`.

## R4. T007 under decision 128 (amendment 001, as it stands)
- Lead decision 2026-12-17 under decision 231, for the owner's morning review: "fails on the hook rule" reads as "the
  hook check reports a failure against the candidate's direct parent". Music's run on P16 (recorded by hash only):
  129-s002 6 of 9 and 129-s003 3 of 9 hook phrases report failure against the direct parent; all four 129 candidates
  report against O; 103-s003 is the negative control. The direct-parent run is the verdict of record. No code change and
  no Music number moved.

## R5. Cross-check with research's hook guard (spec notes, 2026-12-16)
- Read-only comparison: 63 stored steps compared, 37 agree, 26 disagree, each disagreement explained (the guard reads
  only the lead's top line; decision 128 allows timing). Planted cases: 72 compared, 54 agree, 18 disagree, explained.
  Private inputs stay out of git.

## R6. Open owner question Q2
- Making the hook checks blocking through `required` would reverse decision 128 (same question as MG-3628 SC-2). It
  stays the owner's; the built feature keeps them report-only. No default is taken here.
