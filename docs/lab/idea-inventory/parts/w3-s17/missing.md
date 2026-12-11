# W3 slice 17: missing and partly done ideas, by theme

Pin f91f77541. 33 of 33 files read (two data files read record by record through their free-text fields and anomaly
rows; see receipts.tsv). No file in this slice held result values, so none was deferred. Spend proposals (MG-1079
budget profile; the money guards in RP-200 rows 6-9) were read but given no idea row, as the receipts brief says.

## Generating from a brief

- R-IDEA-11706 (missing): the studio always tells the model "Tempo: 120 BPM" and "Metre: 4/4", even when the person
  set neither (plan_editing.cpp:427-449). The model cannot tell a default from a choice, so a "slow waltz" brief
  still says 120 BPM in 4/4.
- R-IDEA-11707 (partly done, dup-of R-IDEA-7073): the offline planner silently uses the default preset for an
  unknown genre name (18 of 23 names in X2).

## Editing a song

- R-IDEA-11710 (missing, dup-of R-IDEA-7021): every edit replaces the whole score; no edit names a track or note.
- R-IDEA-11712 (missing): no test shows that changing one track-section leaves every other cell's notes unchanged.
  A musician who regenerates one part cannot be sure the rest stays put.
- R-IDEA-11711 and R-IDEA-11721 (partly done, dups): branch promotion under interleaved editing, false refusals
  and the kill, disk-full and power-loss matrix are not all tested.

## Exporting and getting the music out

- R-IDEA-11714 (partly done, dup-of R-IDEA-10101): MIDI export still has no failure class for musical loss.
- R-IDEA-11723 (partly done, dup-of R-IDEA-7331): chord map, motifs, section energy and tension and track roles
  are not written to MIDI, so re-import resets them.
- R-IDEA-11724 (partly done): overlapping same-key notes are shortened and reported; there is no lossless option
  that moves the second note to another channel or track.
- R-IDEA-11702 (partly done): the secret and path scan before a package was done once by hand; no reusable command.

## Measuring the music

- R-IDEA-11715 (missing): rhythm.accent_alignment changes when every velocity is scaled (analysis.cpp:418 divides
  the raw gap by 64), so a softer copy of the same song scores differently.
- R-IDEA-11725 (partly done): metric cards exist, but invariance results and format-loss effects per metric are
  not documented.

## Paper and study tooling

- R-IDEA-11716 (missing): the citation identifier check reads only manuscript.md, not the technical report.
- R-IDEA-11717 (missing, dup-of R-IDEA-5321): the drift test fails on any real r6 marker in the manuscript, so
  filled numbers cannot be guarded by it.
- R-IDEA-11718 (partly done): paper inputs outside the split map are placed on paper only; moves wait for X06.
- R-IDEA-11719 (partly done): reviewer test requests are classified per claim, not each request.

## Records, licences and rater data

- R-IDEA-11701 (missing): no dated record of the provider terms version per paid key or of the LM Studio terms.
- R-IDEA-11703 (partly done): the rater consent rule (aggregates only by default) waits for the owner decision.
- R-IDEA-11704 (partly done): the output path pattern for the study waits for the operator (READY E19).
