# Data model: E51, E48 and E49 migration (MG-940)

Shared entities (recorded input, steps file, constants description, overrides block, equivalence report) are as in
specs/930-mg-930-migrate-e02-to-cli/data-model.md.

## E51

- **Passage row**: passage_id (from the label), scored rules (subset of RULES present in `expected` or
  `expected_absent`), status (`observed`, `voice_refused`, `cadence_refused`, `no_mgl`), per rule the key sets
  expected, product, reference, detector, and the hard-negative flag (plant rule equals the rule and polarity is
  negative). Validation: label `kind` is `rule` or `worked_example`; LIMIT counts per (plant rule, polarity) cell.
- **Match key**: (rule_id, subtype, voices tuple, tick, cadence reasons tuple or ()); rendered as Python `str` for
  ordering and output (research W3).
- **Tally**: tp, fp, fn, precision, recall, precision_ci, recall_ci, f1, hard_negatives, hard_negative_false_alarms.
- **Verdict**: unscored (tp + fn == 0) / fails / holds / undetermined against PASS.
- **Disagreement row**: unit, rule, key (strings), product, reference, detector, category
  (definition_difference / product_error / reference_error).
- **Coverage row**: unit, status (passages, songs `name|sSEED`: observed, excluded, voice_refused).

## E48

- **Statement**: id, song, class, label, text (from statements.jsonl).
- **Statement verdict**: id, song, class, label, parts (labels), flagged, not_checkable.
- **Tally**: cu [flagged, n], sup [flagged, n], nc [not checkable, n]; proportions {k, n, rate}.
- **Arm count**: contradicted, unsupported, supported, not_checkable, statements, items, rate, not_checkable_share,
  per_item [{item, statements, flagged}]; stored adds models, facts_left_out, splitter_recall; critic adds run, label,
  songs_refused.
- **Consistency row**: song, pairs, unchanged, flips, repeat_identical; totals and repeat-identical proportion.

## E49

- **Call row**: arm, seed, document and every reply key except `finding_list`.
- **Finding row**: arm, mode, seed, document, index, stage, kind, class (CLASS map, else unclassified); roundtrip
  findings add property and reason.
- **Arm summary**: calls, cases, optional count keys, coverage min/max, findings_by_kind, distinct_findings.
- **Roundtrip census**: documents, not_loadable, held/failed per P1..P5, rates.
- **Census state**: incomplete list (excluded calls, arms short of target) driving not_estimable.
