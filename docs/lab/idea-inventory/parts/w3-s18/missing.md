# W3 slice 18: missing and partly-done ideas

Pin f91f77541. Statuses checked against .autonomy/ledger.json, docs/lab/paper/ledger.json, docs/lab/engineering/backlog/ and code at the pin. Details are in ideas.tsv.

## Hear and analyse

- R-IDEA-11830 (partly done): the local Qwen critic runs only inside a whole-song pipeline; the studio CLI refuses local:qwen and `studio critique run --critic role` runs on mock or replay only.
- R-IDEA-11829 (missing): some metrics read the chord map instead of the notes, or score a missing feature as best (leap_recovery with no leaps); they should read realised notes or say "not applicable".
- R-IDEA-11840 (missing): MGL and imported songs record no style preset, so analyze uses the progressive_trance profile unless --weights is given.
- R-IDEA-11842 (missing): two different rankers are both called "composite" (analyze's weight-profile composite and `studio lab rank --ranker composite`).

## Generate

- R-IDEA-11841 (missing): MGL VOICING is still recorded only; it does not change the harmony notes.

## Recover and provenance

- R-IDEA-11801 (partly done): spend-journal failure fixtures are designed but no class has a log, four classes have no named fixture, and the lock-release and replay rule is not written.
- R-IDEA-11831 (missing): local model runs do not record server and model identity, stop on a change, or log whether the seed was honoured.

## Paid-run accounting

- R-IDEA-11807 (missing): prompt-cache and batch spend accounting has no feature and no trigger before a paid study uses them.

## Evaluation and study design

- R-IDEA-11800 (partly done): an exact re-run checks the d* design, but its acceptance tolerance is still a fixed literal, not one set from the Monte Carlo standard error.
- R-IDEA-11832 (partly done): product lock and edit-cost scoring follows the golden rules; the independent oracle (MG-1102) is pending.
- R-IDEA-11836 (partly done): the oracle independence check exists; the agreement gates, the disagreement register and the "measurement not agreed" label do not.

## Documentation and tooling

- R-IDEA-11810 (partly done): two doc consolidation waves landed; the remaining rows wait on code readers, and there is no committed link and anchor check.
- R-IDEA-11818 (partly done): `studio corpus` covers census, read and taxonomy; the four helper forms that step scripts still import from corpus.py have no C++ form.
- R-IDEA-11823 (partly done): the round-wording allow-list and check are registered; the research section of CLAUDE.md and most live text still use round wording.
