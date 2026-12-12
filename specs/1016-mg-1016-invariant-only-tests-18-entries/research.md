# Research: MG-1016

## R1 Test vehicle
- Decision: fixture-fed C++ programs on the `r7_entry_cases` harness, registered with `mg_r7_converted_test`
  (RUNNER mg_core_tests, ALLOW_INCLUDES tests/r6/r7/entry_cases.h, ALLOW_LINKS r7_entry_cases, OLD_HARNESS none).
- Rationale: the harness already builds run folders from committed recorded dev cases, runs `mg_evidence entry
  analyze` as a subprocess and reads envelopes and written files; it is product-free and checked by
  `governance.r7_test_oracle_allowlist`. Registering through the helper keeps that check covering the new programs.
- Alternatives: a standalone executable (escapes the allow-list check: rejected); Python (C++-first rule: rejected).

## R2 Cases used (from the existing recorded archives, read-only)
- E17: `crash-seed` (a timed-out seed attempt is in the listing; n_units 24 over paired seeds; no excluded unit),
  `crash-song` (main-12 excluded, n_units 23), `void-crash-song` (raw.json row main-12 `technical_failure`).
- E42: `changed-set` (main-07.json changed: not_estimable, reason names it, empty listing), `perfect` with the step
  record edited at test time (one paraphrase dropped for brief main-01: exit 5, `entry.validation.steps`, message
  names main-01), `parse-failure-and-crash` (pair main-03-p01 parse_failure `paraphrase`, agree false).
- E31: `support` built with arm-C `album links` replies set to the arm-B reply of the same album and seed (B-C row
  estimate 0, n 15, `b_c_by_construction` true, outcome support); analysed twice, records byte-identical.
- Expected values are the hand-written constants the old tests assert for the same cases (E17-058/059, C13 row,
  E42-185, the parse-failure check, E31-BC), restated here independently; the new tests do not include the old ones.

## R3 Mutants (FR-009)
- step_loops `--mutate drop-timeout`: the timeout row is removed from the recorded listing before analysis, so the
  "attempt kept" check fails.
- pair_fields `--mutate keep-set`: the changed-set case is replaced by the unchanged `perfect` case, so the named
  refusal check fails.
- by_construction `--mutate c-differs`: arm-C replies are not replaced, so the estimate-0 check fails.
- Each mutant is a `WILL_FAIL` CTest; one run log each is kept as evidence.

## R4 Map check test list
- Decision: the check runs `ctest --show-only=json-v1 --test-dir <build>` once and extracts test names with a regex
  (`"name" : "..."` of the tests array), not `string(JSON)` (the document holds about 2,000 tests).
- Retained rule (FR-012): a `retained` row may not name `research.r6_*` or `research.r7_equiv_*` tests (the harnesses
  MG-1085 retires); `harness` rows name exactly those.

## R5 Map content (repository facts only)
- `native-new`: E17 (step loops), E42 (pair fields), E31 (by construction).
- `retained`: E17 call provenance (`evidence.r8_call_provenance`, MG-1015), E01 `cli.r6_studio_deterministic`, E04
  `cli.r6_studio_lab_plant_detect_rank`, E34 `core.r6_injection_probe` and `cli.r6_toolsafety_inject`, E35
  `core.r6_schema_fuzz`, E36 `cli.r6_toolsafety_limits`, E41 `core.r6_metamorphic_transforms` and
  `core.r6_metamorphic_inverse`, E49 `core.r6_mgl_grammar_fuzz` and `core.r6_mgl_grammar_fuzz_planted`, E51
  `cli.r6_theory_check`, E52 `cli.r6_theory_key` (test names verified in the configured list).
- `harness`: every one of the 20 entries keeps a row naming its `research.r6_eNN` (the full invariant set is proven
  there today); E06 names assertion E06-22 and E29 names E29-21 for the step-loop invariant.
- `pending`: E08 recovery (MG-1085, AC06), E41 full relation coverage (F13), E51/E52 independent oracle boundary
  (F34, MG-1049/MG-1050).
- Whether a retained test proves the whole invariant is a reviewer judgement; the rows say "partial" in notes where
  the retained test covers only part, and the harness row stays until MG-1085 ports the rest.
