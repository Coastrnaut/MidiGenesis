# Disposition of the two one-off measurement scripts (MG-2739 AC-4)

| Script | Plan said | What happened | Commit | Caller | Successor |
|--------|-----------|---------------|--------|--------|-----------|
| scripts/register_layout_measure.py | move to docs/lab/eng-support/tools/ | deleted (MG-869 T016/T017) | 74b1f78b6 | none | none |
| scripts/source_register_replay.py | move to docs/lab/eng-support/tools/ | deleted (MG-854) | 174efe44e | none | none |

`git ls-files` (2026-12-12) finds neither name anywhere. Lead decision (reversible, overnight authorization): the
record is corrected to "deleted, not moved" rather than restoring the files, because they had no caller and
restoring them would add Python against the C++-first rule. Their last content stays in git history at the parent
of each commit above. `[deleted-returned]` keeps both (and MG-869/870/873's other deleted scripts) from returning.
