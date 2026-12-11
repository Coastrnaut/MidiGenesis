# w4-s16 missing and partly-done ideas

Slice w4-s16 (61 files, pin f91f77541). Rows are in ideas.tsv; each line names the gap.

## Brief, plan and adherence checks
- R-IDEA-21649 (partly done): plan targets are scored against the brief only after the fact; no gate at the prose-to-plan handoff.
- R-IDEA-21650 (partly done): tempo and genre defaults are announced; other open brief fields and alternative readings are not shown.
- R-IDEA-21651 (missing): tempos stated in eighth or dotted-quarter units are not converted to the quarter-note tempo.
- R-IDEA-21652 (missing): no omitted-target baseline, so default hits such as 4/4 count as instruction following.
- R-IDEA-21666 (partly done): checks are not split into exact surface checks and estimated analysis-dependent checks (key, chords, sections) with error and alternatives.
- R-IDEA-21665 (missing): the plan lint does not list the faults it cannot see, and no self-check pass covers them.

## Evaluation validity and guards
- R-IDEA-21657 (missing): no guard for output that passes every rule check but is musically degenerate.
- R-IDEA-21667 (missing): check-driven selection and repair report no variety beside compliance and no independent audit sample.
- R-IDEA-21661 (missing): structure and pattern measures are not validated against annotators or another independent construct.
- R-IDEA-21610 (partly done): no benchmark-rigour audit of each experiment's scoring code (for example refusals scored as success).
- R-IDEA-21641 (partly done): chord fit is a defined measure but deliberate melody-chord independence is not treated as style.
- R-IDEA-21621 (partly done): recurrence is not scored against style-relative bands; more repetition is not always better.

## Comparison arms and research design
- R-IDEA-21653 (missing): no arm where the same LLM writes notes directly, scored field by field against plan-then-compile.
- R-IDEA-21658 (missing): no arm where the model drafts freely and then encodes the draft as MGL.
- R-IDEA-21602 (missing): detailed validator feedback is not compared with a bare pass/fail verdict plus retries.
- R-IDEA-21603 (partly done): the role pipeline is not compared with one agent on the same partition and token budget.
- R-IDEA-21609 (missing): provider effort setting is not treated as a study factor.
- R-IDEA-21613 (partly done): the share of a model's stated musical ideas that reach the MIDI is not measured.
- R-IDEA-21601 (missing): unscreened HCI full texts flagged by the scout are still unread.

## Editing and regeneration
- R-IDEA-21600 (partly done): region regeneration has little steering beyond one parameter.
- R-IDEA-21606 (partly done): the edit format for model revisions (musical units, note indices or whole sections) is not chosen by test.
- R-IDEA-21608, R-IDEA-21660 (partly done): changes outside the target are refused only in locked regions and not measured for unlocked ones.
- R-IDEA-21659 (partly done): no per-edit seam or form-fit report at the edges of a regenerated span.
- R-IDEA-21605 (partly done): parts written in parallel do not see each other's declared changes, so their clashes go unchecked.

## Musical structure and realisation
- R-IDEA-21662 (partly done): no per-occurrence development operations in LLM plans and no warning when a plan only copies its motif.
- R-IDEA-21615 (partly done): plans cannot set how close a later section should be to the theme.
- R-IDEA-21639, R-IDEA-21663 (partly done): boundary marking (long note, rest, cadence) is not measured on realised notes at declared ends.
- R-IDEA-21642 (partly done): theme type (sentence, period and others) is not checked on realised melodies.
- R-IDEA-21618, R-IDEA-21619, R-IDEA-21620 (partly done): style-relative seam conventions, boundary drum fills from both sections and chorus contrast checks are incomplete.
- R-IDEA-21640 (missing): no per-note chord-function classification or anchoring index.
- R-IDEA-21643 (missing): no report of whether the lead sits in an outer voice.
- R-IDEA-21646 (missing): no report of when the lead first enters and when the first hook arrives.
- R-IDEA-21647 (partly done): no complexity report for recurring album motifs.
- R-IDEA-21616 (partly done): novelty is not balanced against typicality in rule engines.
- R-IDEA-21617 (partly done): drums are not written from bass and guitar onsets, and cross-track groove fit is not measured.
- R-IDEA-21644, R-IDEA-21645 (partly done): swing and humanised timing do not depend on tempo or role, and plausibility ranges do not depend on style.

## Providers, budget and privacy
- R-IDEA-21611 (partly done): request parameters are not checked for each provider and pinned model version.
- R-IDEA-21612 (partly done): reasoning-token counts reported by providers are not labelled as unverified.
- R-IDEA-21634, R-IDEA-21635, R-IDEA-21636 (partly done): no monitor for growing context per task, no report of the cost of attempts that hit the cap, and role budget shares are not set in cost units.
- R-IDEA-21637 (partly done): no keyed resend for providers that support idempotency keys.
- R-IDEA-21631 (missing): no measure of the personal content in payloads sent to providers.
- R-IDEA-21632 (partly done): allowlisted hosts that relay or redirect to other destinations are not refused.

## Persistence, export and reproducibility
- R-IDEA-21625 (missing): MusicXML and MIDI export losses are not counted per category with an independent reader.
- R-IDEA-21626 (partly done): no crash injection at each persistence point.
- R-IDEA-21627 (partly done): archives do not fully describe themselves (no complete schema or tool-version record).
- R-IDEA-21628 (partly done): release rebuilds are not yet byte-identical.
