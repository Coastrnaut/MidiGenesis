# Contract: grammar fuzz report (MG-726)

- `runGrammarFuzz(options) -> GrammarFuzzReport`; never throws (stage exceptions are findings).
- Report JSON `midigenesis.mgl.grammar_fuzz.v1` (sorted keys): `schema`, `seed`, `k`, `mode`, `cases`, `valid`,
  `invalid`, `production_coverage` (0..1), `alternative_coverage` (0..1), `uncovered` [ids], `production_counts`
  {name: n}, `alternative_counts` {id: n}, `class_counts` {class: n}, `findings` [{kind, stage, case, detail}],
  `case_records` [{index, mode, class, production, bytes, sha256, expected, codes}]. No timings, no paths.
- `timingsJson()`: [{index, bytes, seconds}] plus `slow` (count over the 2 s soft budget) and `max_seconds`.
- `caseListText()`: one LF-terminated line per case `index<TAB>mode<TAB>class<TAB>production<TAB>bytes<TAB>sha256`.
- Finding kinds: exception, timeout, unbounded, unsanitized, roundtrip (MG-166), expectation, stability,
  disagreement (MG-726).
- Expected codes by class: token_deletion, wrong_keyword, swapped_items, unclosed_block -> `mgl.parse.`;
  duplicate_singleton -> `mgl.parse.duplicate_statement` | `mgl.parse.duplicate_item`; out_of_range_number ->
  `mgl.sem.range` (host production `number`); undeclared_reference -> `mgl.sem.unknown_reference`; bad_duration -> `mgl.parse.bad_duration`;
  bad_chord -> `mgl.parse.bad_chord`; excess_nesting -> `mgl.parse.too_deep` (each verified at implement time against the
  diagnostics and against the host production's published `codes`/`follow`).
