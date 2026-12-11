# w4-s24 missing and partly-done ideas (pin f91f77541)

Slice: sixteen literature review records (review-round4-C12..C20 and review-round5-C01..C07). Most ideas repeat earlier inventory rows (dup-of named in ideas.tsv); this list groups them for the owner.

## Provider requests and completion
- R-IDEA-22400 (missing): the older requestPlan loop resends the request after any provider error, including timeouts (src/ai/ai.cpp:271).
- R-IDEA-22403 (partly done): on the plan path nothing compares the delivered song with the requested sections and length after a normal stop.
- R-IDEA-22438 (partly done): role claims of "fixed" or "done" are not required to cite a measurement of the current revision.
- R-IDEA-22431 (partly done): retries do not yet send the model detailed, located validator errors.

## Plans, briefs and structure
- R-IDEA-22429 (partly done): the step from prose brief to plan targets is not measured on musician-style briefs.
- R-IDEA-22430 (missing): no comparison of plan-then-compile against direct note writing with the same checks and best-of-k.
- R-IDEA-22432 (partly done): no check that realised notes mark planned phrase boundaries.
- R-IDEA-22412 (partly done): realised notes are not verified to carry the planned motif; recurrence counts tags.
- R-IDEA-22419 (partly done): recurrence targets have no upper bound against loops.
- R-IDEA-22420 (partly done): two open-access leads for the section-plan claim are still unread.
- R-IDEA-22423 (missing): the album palette constraint has no symbolic grounding.

## Parts, groove and selection
- R-IDEA-22413 (partly done): no measurement of whether per-part ranges reduce collisions and crossings.
- R-IDEA-22416 (partly done): cross-part metrics are not read against a shuffled-pairing baseline.
- R-IDEA-22417 (partly done): swing reference ranges do not depend on tempo.
- R-IDEA-22410 (partly done): no check that diversity-aware selection keeps the top-scoring candidate.

## Editing, revision and recovery
- R-IDEA-22436 (partly done): any stale proposal is refused, even when disjoint from later changes; no rebase on the commit path.
- R-IDEA-22437 (partly done): workspace edits replace the whole score; no track, region or note-addressed edit.
- R-IDEA-22441 (partly done): the studio revision pass localizes against the song's own median and guards critic metrics, not the brief's constraints.
- R-IDEA-22439 (partly done): a failed agent run cannot be restarted from a chosen step with an edited input.

## Originality and reproducibility
- R-IDEA-22425 (partly done): the overlap screen ignores inner voices and re-rhythmed or ornamented copies.
- R-IDEA-22427 (partly done): determinism is shown on one machine and build, not for recorded LLM plans.

## Agent organisation
- R-IDEA-22435 (missing): no test of role agents against a budget-matched single agent following the same role partition.
