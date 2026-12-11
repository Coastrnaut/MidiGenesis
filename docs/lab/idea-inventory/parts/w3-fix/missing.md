# w3-fix missing and partly-done ideas (rev08-toulmin.json, pin f91f77541)

Scope: rev08-toulmin.json only (coordinator dropped rev02-link-verdicts.csv and rev01-link-ledger.csv; those stay with w3-s14). These rows supersede the w3-s15 rows for this file; most are dup-of earlier ids, cited in the evidence column.

## Checking what the plan and engines produce
- R-IDEA-13103 (partly): every failed plan attempt should carry code and position; budget/protocol failures lack them.
- R-IDEA-13104 (partly): repair turn still sends codes only; no located-vs-bare comparison.
- R-IDEA-13105 (partly): no rule- and lock-level validator soundness census.
- R-IDEA-13109 (partly): region edits are guarded by a whole-head base revision only; a wrong bar range applies silently without a content anchor.
- R-IDEA-13116 (missing): RNG stream stability under renames and bar insertion.

## Recovery and history
- R-IDEA-13119 (partly): power loss and failed fsync untested.
- R-IDEA-13121 (partly): second-machine archive transfer and schema refusal untested.

## Export
- R-IDEA-13117 (partly): no outside reader re-reads exports.
- R-IDEA-13118 (partly): MusicXML still drops some fields.
- R-IDEA-13143 (partly): overlap screen error rate unmeasured.
- R-IDEA-13144 (partly): no provenance/AI marks in exports; record not tamper-evident.

## Privacy and provider layer
- R-IDEA-13124 (partly): live relay/redirect test of allowlisted hosts.
- R-IDEA-13126 (partly): locality arm and full serving configuration per call.
- R-IDEA-13127 (partly): capability-gating benefit unmeasured.
- R-IDEA-13128 (partly): cost per valid output, local compute.
- R-IDEA-13129 (partly): cap-hit and billed-vs-declared checks.
- R-IDEA-13131 (partly): state-based completion check for normal-but-incomplete runs.

## Metrics, selection and measurement studies
- R-IDEA-13107 (missing): two-coder agreement on failure categories.
- R-IDEA-13111 (partly): engine seed spread unmeasured.
- R-IDEA-13112 (missing): budget-matched single agent vs role agents; shared plans and locks in parallel runs.
- R-IDEA-13133 (partly): optimiser-gaming hidden-endpoint test.
- R-IDEA-13134 (partly): genre bands not derived from a human corpus.
- R-IDEA-13136 (missing): diversity of retained alternatives vs random subsets.
- R-IDEA-13137 (missing): chord-tone ratio with independently inferred labels.
- R-IDEA-13139 (missing): range bounds vs unbounded overlap/crossing.
- R-IDEA-13140 (missing): cross-part metrics against shuffled and real references.
- R-IDEA-13142 (ledgered, calibration open): album reuse checker false-positive rate.

## Reproducibility and research reporting
- R-IDEA-13145 (missing): second-machine censuses and outsider trace.
- R-IDEA-13146 (missing): fixed-interface component-swap sign stability.
- R-IDEA-13148 (missing): about 40 contrary sources not in the MG-doc archive and several locator errors.
