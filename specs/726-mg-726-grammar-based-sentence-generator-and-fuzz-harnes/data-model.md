# Data model: MG-726

- GrammarFuzzOptions: seed (20261203), k (50), mode (coverage | uniform), maxDepth (6), maxBytes (4096), maxCases
  (20000), invalidPerClass (k), caseSoftSeconds (2.0), robustness (MG-166 FuzzOptions: caseSeconds 10, maxNotes 20000),
  productions (table, default grammarProductions()), parseFaultHook.
- FuzzCase: index, mode (valid | invalid), mutationClass ("" for valid), production, text, alternatives (ids used),
  expectedCode, expectedLineFrom, expectedLineTo, sentenceLine.
- GrammarFuzzFinding: kind (exception | timeout | unbounded | unsanitized | roundtrip | expectation | stability |
  disagreement), stage, caseIndex, detail.
- CaseResult: codes (code@lineoffset, sorted), inputBytes, seconds, slow (> soft budget), parsed, compiled.
- GrammarFuzzReport: schema, seed, k, mode, cases, valid, invalid, productionCounts, alternativeCounts, classCounts,
  productionCoverage, alternativeCoverage, uncovered, findings, caseRecords; timings separate.
- Mutation classes: token_deletion, wrong_keyword, swapped_items, unclosed_block, duplicate_singleton,
  out_of_range_number, undeclared_reference, bad_duration, bad_chord, excess_nesting.
