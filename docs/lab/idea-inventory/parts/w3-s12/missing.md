# w3 slice 12: missing and partly-done ideas

Pin f91f77541. 33 of 35 files read in full; 2 outcome-bearing files deferred (midi-tooluse-evidence.md,
midi-tooluse-traces.md). Ids R-IDEA-11200..11271.

## Generating songs with the AI roles

- R-IDEA-11258 (partly done): per-role answer length, tool turns, session token total, repairs and a tools-off switch
  exist only on unmerged run builds; main has none of them.
- R-IDEA-11261 (partly done): the plan tool loop has no stop-on-valid rule and the bench has no equal-spend resampling
  baseline; the checker already returns specific diagnostics.
- R-IDEA-11264 (partly done): the record-backed "best MIDI files" section is a draft outside the songwriter guide.
- R-IDEA-11252 (missing): the blocked provider arms (direct notes, roles vs one generalist, tool-grounded diagnosis,
  model comparison) have no study or id.

## Hearing and judging songs (metrics, key verdicts, listening)

- R-IDEA-11254 (partly done): key adherence still reads the legacy key, so a song with no key can pass a C major target.
- R-IDEA-11256 (partly done): role separation median, drums on channel 10, stepwise 0/0 and final-chord order differ
  from their cards; only acceptance cases exist (MG-1106).
- R-IDEA-11216 (partly done): full metric report and the accent-alignment relation wait on MG-1058.
- R-IDEA-11227 (missing): no golden tests the on-beat filter where absolute tick and tick-in-bar disagree.
- R-IDEA-11242 (partly done): the listening packet command exists; the session record and MG-1140 are pending.
- R-IDEA-11268 (partly done): no independent oracle for the adherence rule, relation table or continuity endpoint
  (cadence is covered by MG-1049).

## Editing under locks

- R-IDEA-11270 (partly done): seam metrics exist, but motif continuity and an independent seam oracle do not.
- R-IDEA-11229, R-IDEA-11230 (partly done): H3's power limit and per-arm lock-refusal counts are drafted, not in a
  registered protocol.
- R-IDEA-11247 (missing): two supporting links for the scoped-edit claim are unreviewed and uncached.

## Recovering and reproducing runs

- R-IDEA-11237 (missing): wire-log dispatch rows carry no cell key, so sends cannot be matched to song cells.
- R-IDEA-11251 (missing): no step reruns the determinism checks on a second machine with the same build.
- R-IDEA-11244 (missing): no repeatability check of local Qwen plans under fixed settings.
- R-IDEA-11212 (missing): some artifact-manifest.json keys use backslashes.

## Records, oracles and documentation

- R-IDEA-11241 (missing): nothing parses or checks the research ledger.
- R-IDEA-11265 (missing): no check that goldens are committed before the oracle code.
- R-IDEA-11266, R-IDEA-11267 (partly done): the oracle guard does not require fileformat targets by name and checks links
  by prefix only; metric_family and fileformat lack authorship records and pinned hand goldens.
- R-IDEA-11220, R-IDEA-11222 (missing): the AS key profile is unverified and its appendix source is not obtained.
- R-IDEA-11262 (missing): role_tools.cpp still says MG-375 "measured a benefit".
- R-IDEA-11263 (missing): the bench field accepted counts refinement proposals, which is easy to misread.
- R-IDEA-11204 (partly done): the history locator has no rows yet for the X06 deletions.
- R-IDEA-11231, R-IDEA-11245 (missing): new lock literature is not in the register; CS-6 lacks wrong-fact cells.
