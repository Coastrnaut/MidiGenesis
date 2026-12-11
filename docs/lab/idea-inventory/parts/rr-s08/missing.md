# rr-s08: missing and partly done ideas, by theme

Slice rr-s08 (re-read with receipts at pin f91f77541): 20 of 20 files read in full; 60 ideas
(23 implemented, 15 ledgered, 14 partly done, 8 missing). Most rows are dup-of earlier rows (w2 and later parts);
each row keeps both citations.

## Editing a song (edit)
- R-IDEA-30801 (missing): edits that name one note or track by id, instead of sending a whole replacement score.
  A musician or agent changing one note today has to send the whole song, and a bad reference comes back as a
  generic score-reader error.

## Generating a song (generate)
- R-IDEA-30827 (missing): structured generate has no metre or duration option (src/cli/main.cpp:59), so a brief's
  metre and length can only be given in prose.
- R-IDEA-30831 (missing): MGL has no genre or style statement, so a plan cannot say its genre and analyze has to
  guess the weight profile.
- R-IDEA-30835 (partly done): plan targets are checked against the brief and the key is judged from the notes in the
  studio adherence path, but the older prompt-adherence path still scores the declared key.
- R-IDEA-30838 (partly done): the undecided key verdict exists; the third key profile is still not recorded as
  verified.
- R-IDEA-30808 (partly done): the product and the benchmark allowed different numbers of plan repair turns; results
  should state the limit in force.

## Recovering work after a failure (recover)
- R-IDEA-30820 (missing): a cell ended by a provider credit refusal is written to the done list, so resume skips it
  and the song is lost unless someone copies skip lists by hand.
- R-IDEA-30819 (missing): bench has no single-cell selector, so one uncertain or refused cell cannot be rerun on
  its own.
- R-IDEA-30809 (partly done): run folders get a manifest, but the copy outside the working tree is still a manual
  step (the recorded corpus was lost once).
- R-IDEA-30816 (partly done): connect without --preflight still needs a key file and ignores the key ring
  (src/qt/keyfile.cpp:12).
- R-IDEA-30840 (partly done): attempt records still need a typed refusal code (the MCP path renames
  ws.service.locked), an enforced arm order and an index re-check command.
- R-IDEA-30842 (partly done): builds are not yet byte-reproducible across folders, and the evidence record does not
  hash every release-folder file.

## Metrics a musician reads (hear)
- R-IDEA-30846 (partly done): relation declarations still need a full review against each formula.

## Experiment and test tooling (other)
- R-IDEA-30806 (partly done): there is no check that catches an unlogged command run whose output is used.
- R-IDEA-30811 (missing): the tool-safety fuzz stack overflow from a development build was never rechecked on the
  release build.
- R-IDEA-30812 (missing): no governance check keeps product tests off registered songs and seeds.
- R-IDEA-30818 (missing): the analysis-step time bound is fixed and was hit under machine load.
- R-IDEA-30845 (partly done): runner speed and the MG-965 wording note are still open.
- R-IDEA-30841 (partly done): the owner has not yet decided whether oracle or product values are primary.

## Research, release and owner items
- R-IDEA-30851 (partly done): the xml.xsd licence line and the qt-docs note are not in yet.
- R-IDEA-30852 (partly done): owner decisions (empty private PDF, narrowed audit scope) and two disclosures are
  still open.
- R-IDEA-30859 (partly done): the blocked LLM comparisons have not all been run.

Not inventoried (funding exclusion): spend, cap, key and lane-driver items in deviations.md items 24, 25 (cap),
33-37, 43-45, 47, 48, 50, 51, 53, 55-64, and findings FB-067, FB-072, FB-074 and FB-078.
