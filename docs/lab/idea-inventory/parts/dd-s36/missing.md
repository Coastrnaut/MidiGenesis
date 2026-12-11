# dd-s36 missing and partly-done ideas

Source: the 12 files of manifests/dd-s36.tsv, read directly at f91f77541 (every line). No result values copied.

## Generate

- R-IDEA-43600 (missing): calibrate genre bands per role. A band calibrated on whole arrangements is applied to a
  single lead line, so the lab cycle cannot succeed; c06 only dropped the band.
- R-IDEA-43601 (partly done): report parameter and seed insensitivity in lab cycles. The shortlist skips near-duplicates,
  but nothing flags parameters or seeds that give identical output.
- R-IDEA-43618 (partly done): set product defaults for role tokens, role turns, plan tokens and repairs from the T2 and
  O studies. MG-1128 separates the plan limit only.
- R-IDEA-43623 (missing): arm comparisons on fresh briefs with a Qwen stratum (RP-031 used tuning briefs, Claude only).
- R-IDEA-43626 (missing): re-measure the avoid-list and the phrase_bars fix on the freeze build before the guide relies
  on them.
- R-IDEA-43627 (partly done): "best MIDI files" section for the songwriter guide; the draft exists, but the section is not merged.

## Hear

- R-IDEA-43602 (partly done): the key verdict on empty or flat notes. key_estimate marks it undefined, but the verdicts still
  use the legacy C major.

## Recover

- R-IDEA-43605 (partly done): one custody and song-keeping audit across batches. MG-1044 verifies one run folder.
- R-IDEA-43606 (missing): per-cell kept-song record in bench results, and a final block on runs that do not commit.
- R-IDEA-43607 (missing): index.csv layout for offline evidence song folders.
- R-IDEA-43632 (missing): a bounded wait when the store is in flight (document.cpp flushPending has no limit).

## Export

- R-IDEA-43608 (partly done): a MIDI parse check for kept songs (in MG-1044 code, not yet in the audit).

## Spend safety

- R-IDEA-43634 (partly done): tighten the dry-run worst-case cost. MG-1153 only checks E >= billed.

## Evidence checks and research method

- R-IDEA-43609 (missing): synthetic fixtures carry real:true; mark them not real, or make checkers reject them.
- R-IDEA-43612 (missing): round each reported figure once from its full value.
- R-IDEA-43615 (missing): a plain placeholder-count command instead of the awk regex one-liner.
- R-IDEA-43622 (missing): interleave arms in paid comparisons to avoid confounding provider drift with arm.

## Governance

- R-IDEA-43631 (missing): CLAUDE.md does not name the Lua DAW host-script exception.
