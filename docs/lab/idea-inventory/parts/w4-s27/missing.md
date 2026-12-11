# w4-s27 missing and partly-done ideas

Slice: 24 literature review and screening records (review-round8-C16, review-round9-C03, screening-C01..C20, two C01 red-team screening logs) at pin f91f77541. Ideas R-IDEA-22700..22752.

## Brief, plan and adherence
- R-IDEA-22702 (partly done): check the LLM's plan against the brief before notes exist; output-vs-plan checks miss plan-stage errors.
- R-IDEA-22703 (partly done): show the readings or defaults chosen for an underspecified brief instead of collapsing silently.
- R-IDEA-22708 (missing): report adherence by constraint load; instruction following drops as constraints pile up.
- R-IDEA-22744 (partly done): check tension-curve adherence when tension is combined with other controls.
- R-IDEA-22752 (partly done): keep a model's "cannot meet this brief" as a typed not-met result when grammar enforcement or repair applies.

## Repair loops and checker gaming
- R-IDEA-22704 (missing): guard against rule-valid but degenerate music; report content loss beside validity.
- R-IDEA-22705 (partly done): compare validator repair, best-of-N resampling and self-critique at equal budget.
- R-IDEA-22710 (missing): audit repaired plans for passing the letter of checks while losing the brief.
- R-IDEA-22718 (partly done): set round caps per constraint family from measured round curves.
- R-IDEA-22719 (partly done): drive repair from checks the reviser cannot see, never from a same-model judge.
- R-IDEA-22720 (partly done): recheck the whole song after local repairs (patchwork risk).
- R-IDEA-22734 (partly done): confirm selected gains on measures the search did not optimise; report selection pressure.
- R-IDEA-22737 (partly done): flag diversity collapse while the rewarded score rises.

## Roles and agents
- R-IDEA-22711 (missing): compare the role ensemble with a budget-matched single agent.
- R-IDEA-22712 (partly done): check parallel role edits for musical clashes, not only overlapping bars.
- R-IDEA-22713 (partly done): use or warn about a critic from the same model family as the writer.
- R-IDEA-22714 (partly done): attribute a failed multi-role task to the role and step from the trace.
- R-IDEA-22715 (partly done): give models analyser facts as estimates with error and alternatives.
- R-IDEA-22716 (partly done): verify a role's "done" against the workspace, not schema validity.

## Editing, saving and export
- R-IDEA-22717 (partly done): bound model edits to the requested region even without locks.
- R-IDEA-22721 (partly done): merge disjoint stale edits and refuse only real conflicts.
- R-IDEA-22722 (partly done): fault-inject the save path beyond process kills (fsync failure, mid-operation crash).
- R-IDEA-22724 (partly done): per-song export loss report and a third-party reader cross-check.
- R-IDEA-22725 (partly done): reopen older-build projects and check notes and MIDI are unchanged or refused clearly.

## Musical analysis and sound
- R-IDEA-22706 (partly done): report motif copy versus development share.
- R-IDEA-22709 (partly done): validate the product's analysers against annotated corpora and show their error.
- R-IDEA-22740 (partly done): style-dependent melody-chord fit and typed non-chord tones.
- R-IDEA-22741 (missing): timbre-aware part-separation warnings for same-register similar-timbre parts.
- R-IDEA-22742 (partly done): tempo- and role-dependent swing and humanised timing.
- R-IDEA-22743 (partly done): write and check section transitions from both neighbours.
- R-IDEA-22748 (partly done): show predictability (information content) as its own dimension.

## Measurement validity
- R-IDEA-22700 (missing): report cross-part fit measures against real and randomly re-paired anchors.
- R-IDEA-22707 (missing): validate structure measures against listeners or annotators before calling them quality.
- R-IDEA-22746 (partly done): calibrate near-duplicate detection with planted transforms and report its error.
- R-IDEA-22747 (partly done): state what the originality screen can and cannot catch.
- R-IDEA-22750 (partly done): measure local-model repeatability separately from hosted APIs.

## Providers, privacy and cost
- R-IDEA-22726 (missing): measure personal or unneeded content in cloud payloads and test redaction beyond surface patterns.
- R-IDEA-22728 (partly done): test the host allowlist against redirect and relay bypasses.
- R-IDEA-22731 (partly done): record local runtime and quantisation with each local call.
- R-IDEA-22732 (partly done): status check before any resend; keyed resend only with provider idempotency keys.
- R-IDEA-22733 (partly done): per-model output budgets from measured length distributions; report cap hits.
