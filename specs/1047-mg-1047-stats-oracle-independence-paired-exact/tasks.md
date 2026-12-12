---
description: "Task list for MG-1047 independent statistics oracle, part a"
---

# Tasks: Independent statistics oracle, part a (MG-1047, F33-a)

**Input**: `specs/1047-mg-1047-stats-oracle-independence-paired-exact/` (spec.md, plan.md, research.md, data-model.md,
contracts/, quickstart.md)

**Tests**: required (constitution V; spec FR-009..FR-014). Goldens, planted rows, refusal cases and planted guard
targets are written BEFORE any oracle code (T003-T013 before T014).

**Implement gate**: Phase 2 onwards starts only after the lead reports MG-1026 done and names the commit to merge;
merge that commit first (T001). Builds and tests only through the token wrappers (quickstart.md), -j 8, below normal.

**Author rule (FR-016)**: while doing any task below, do not open the bodies of `src/analysis/experiment_stats_*.cpp`,
`src/analysis/paired_stats.cpp`, `src/core/portable_math.cpp`, `scripts/experiments/stats.py`,
`tests/r6/stats/stats_reference.py` or `tests/oracles/stats/stats.cpp`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Merge the commit the lead names for MG-1026 (4a43f9d37, merged as 25c94514d) into `round8/mg-1047-1050-oracles` in one go and commit the merge; confirm `tests/governance/r8/oracle_contamination.cmake` exists and is untouched afterwards
- [X] T002 Create `tests/oracles/stats_methods/` with `contract/{goldens,planted,invalid}/` and write `tests/oracles/stats_methods/PROTOCOL.md` (Author, Date, Sources read: the citations of research.md R2, Not read: the FR-016 list, plus the method -> R2 case -> citation table from research.md R2) and `tests/oracles/stats_methods/constants.txt` (`1.959963984540054 | Phi^-1(0.975), double precision | Wilson z`, `1e-7`-style factors need no entry: under 8 digits); PROTOCOL.md also gets the sections of data-model.md (Shared code naming `tests/oracles/metric_family/json.cpp`; Published anchors; Divergence per FR-019; Conventions: two-sided per HWC 2014 §3.1, 1 + 1e-7 "convention of R, secondary")

## Phase 2: Foundational (test material before code)

- [X] T003 [P] [US2] Write `tests/oracles/stats_methods/contract/goldens/wilcoxon_signed_rank_exact.json`: at least 6 hand-worked cases (no ties no zeros; two with tied |d| whose W+ or p changes under ordinal ranks, working shows both; two with zeros under `wilcox` and under `pratt`; empty; all-zero), every field with `tol` "exact", fields n, w_plus, p_greater, p_less, p_two_sided
- [X] T004 [P] [US2] Write `contract/goldens/sign_test.json` (at least 4 cases incl. zeros dropped and all-zero; fields n, positive, negative, zeros, p_greater, p_less, p_two_sided; exact) and `contract/goldens/hodges_lehmann.json` (at least 4 cases incl. odd and even Walsh counts, zeros included, empty -> estimate null; fields estimate, walsh_count; exact)
- [X] T005 [P] [US3] Write `contract/goldens/wilson_ci.json` and `contract/goldens/rule_of_three.json`: 0/n, n/n, an interior k/n, n = 0 (null bounds, reason "n is 0"); Wilson tol "rel:1e-12" with the closed-form working, rule of three exact
- [X] T006 [P] [US3] Write `contract/goldens/clopper_pearson_ci.json`: 0/n and n/n closed forms (rel:1e-12 with working (alpha/2)^(1/n)), at least one interior case from a cited published table (tol "published:<d>"), n = 0 null
- [X] T007 [P] [US3] Write `contract/goldens/exact_binomial.json` and `contract/goldens/exact_mcnemar.json`: k = 0, k = n, an asymmetric p0 case whose two-sided small-p sum differs from doubling, n = 0 (p = 1), b = c = 0 (p = 1), one- and two-sided McNemar; all exact rationals with working
- [X] T008 [P] [US3] Write `contract/goldens/fisher_exact.json`: at least two small tables (one textbook table with citation, e.g. the tea-tasting 4/4 table, and one asymmetric table), an all-zero table (p = 1); fields p_greater, p_less, p_two_sided; exact rationals with the hypergeometric working
- [X] T008a [P] [US2] Write `contract/goldens/hodges_lehmann_ci.json` (research objection 2026-12-09 via PM, FR-018): at least 3 cases: the all-zero n = 8 sample ([0, 0]), a general n = 10 sample with C worked out (n(n+1)/4, the variance term, rounding), and n = 5 where C < 1 (null bounds with the reason); fields estimate, low, high, c, walsh_count; exact; working cites Hollander, Wolfe and Chicken 2014 §3.2
- [X] T008b [P] [US3] Write `contract/goldens/newcombe_paired_score.json` (research objection 2026-12-09 via PM, FR-017): at least 4 tables: no discordant pairs (b = c = 0), one-sided discordance (c = 0), a zero marginal (phi = 0), a general table; plus n = 0 (null, "n is 0"); fields diff, low, high, phi; tol rel:1e-12; working writes the Wilson limits, phi, delta and epsilon (Newcombe 1998 method 10)
- [X] T008d [P] [US2] (research protocol review S2) Add to `contract/goldens/wilcoxon_signed_rank_exact.json` at least 2 large-n cases (one m = 30, one m = 60, no ties, tol `rel:1e-10`, `algorithm: polynomial`) whose expectations are hand-countable tail cases: all differences positive (p_greater = 2^-m), only the smallest |d| positive (p_less = 2/2^m), and W+ = 3 with ranks 1 and 2 positive (p_less = 5/2^m: the subsets {}, {1}, {2}, {3}, {1,2}), with the counting in `working`, plus, if a Wilcoxon critical-value table is read, the cited tail bound; add `cross_check: polynomial` to every case with m <= 25
- [X] T008e [P] (research protocol review S3) For each method group (paired, HL, proportions, Newcombe) add one golden with a `citation` naming a source actually read (table or page), or mark `published_anchor: "not reached"` and list it in PROTOCOL.md Published anchors
- [X] T008c [P] [US2] Add the NS-10-1 all-ties Wilcoxon case (every |d| equal, mixed signs) to `contract/goldens/wilcoxon_signed_rank_exact.json` and make sure both zero rules have a case
- [X] T009 [P] [US2] [US3] Write `contract/planted/*.json`: one wrong expectation per method group (Wilcoxon p, sign-test count, HL estimate, HL interval low, Wilson low, Clopper-Pearson high, binomial two-sided, McNemar p, Fisher two-sided, Newcombe high), each a copy of one golden with exactly one field changed and `"planted_field": "<case>.<field>"`
- [X] T010 [P] [US3] Write `contract/invalid/*.json` with `expect_exit: 5` and `expect_field`: negative n, k > n, non-integer count, a string "NaN" in diffs and a 1e999 literal (both exit 5 naming `diffs[i]`), level 1.5, 501 non-zero diffs, negative Fisher cell, missing argument, `hodges_lehmann_ci` level 0.9 (field `level`), `newcombe_paired_score` negative `b`
- [X] T011 [US1] Write the planted guard folders: `tests/oracles/planted/strict_header/planted_header.cpp` + a local stub `portable_math.h` (empty, comment only) + `PROTOCOL.md`; `tests/oracles/planted/strict_constant/planted_constant.cpp` holding one 8+ digit literal that also occurs in `include/midigenesis/core/python_math.h` (found with a literal-only grep, bodies not read) + `PROTOCOL.md` + empty `constants.txt`; `tests/oracles/planted/strict_noprotocol/planted_noprotocol.cpp` with no PROTOCOL.md
- [X] T012 Write `tests/oracles/stats_methods/contract/README.md` (provenance, tolerance classes, how to add a case) and `contract/manifest.sha256` over goldens/, planted/, invalid/ (computed with `cmake -E sha256sum`, sorted by path)
- [X] T013 Write the driver `tests/oracles/stats_methods/StatsMethodsContract.cmake` (manifest check with file(SHA256); `--check` on every golden expecting exit 0; every planted file expecting exit 1 and the planted case/field in the output; `--plant ties-ordinal` on the Wilcoxon goldens expecting exit 1; every `cross_check: polynomial` case rerun with the polynomial method agreeing within rel 1e-12; every invalid case expecting exit 5 and its field text; `--list` = 11 ids; FATAL_ERROR on any failure; last line `oracle stats methods contract: <g> goldens, <p>/<p> planted rejected, tie defect caught, <r>/<r> refusals`) and `tests/oracles/stats_methods/Register.cmake` (target + `oracle.stats_methods_contract`, TIMEOUT 300, no PASS_REGULAR_EXPRESSION: judged by exit code)

## Phase 3: User Story 2 - paired exact methods (P1)

**Goal**: AC02. **Independent test**: `oracle.stats_methods_contract` paired goldens pass, tie defect caught.

- [X] T014 [US2] Write `tests/oracles/stats_methods/out.h/.cpp`: canonical JSON writer (sorted keys, `std::to_chars` shortest round-trip, null + reason)
- [X] T015 [US2] Write `tests/oracles/stats_methods/paired.h/.cpp`: doubled mid-ranks (ordinal under the plant switch), Wilcoxon full Gray-code enumeration (n <= 25 non-zero, `wilcox`/`pratt`) and the polynomial method over doubled ranks (26..500, refused above; `algorithm` field; forced by `algorithm: polynomial` for the cross-check), sign test by integer binomial coefficients, HL by sorted Walsh list, `hodges_lehmann_ci` (FR-018, C rounding and 1-based order statistics, level 0.95 only); each formula with its citation comment
- [X] T016 [US2] Write `tests/oracles/stats_methods/main.cpp`: method dispatch, `--in`, `--check` (tol classes exact / rel:1e-12 / published:<d>; missing tol = error), `--plant ties-ordinal`, `--list`, exit codes 0/1/2/3/5 and the refusal line `oracle stats methods: <case>: <field>: <reason>`
- [X] T017 [US2] Configure and build `mg_oracle_stats_methods` through the build token; run the paired goldens and the tie-defect run by hand; fix the code (never the goldens unless the working is shown wrong, recorded in the commit)

## Phase 4: User Story 3 - proportions (P1)

**Goal**: AC03. **Independent test**: proportion goldens pass; refusals exit 5 naming the field.

- [X] T018 [US3] Write `tests/oracles/stats_methods/exact.h/.cpp` (binomial pmf/tails by recurrence, integer coefficients where they fit, hypergeometric support enumeration, small-p two-sided sum with factor 1 + 1e-7) and `tests/oracles/stats_methods/proportion.h/.cpp` (Wilson, Clopper-Pearson bisection to 1e-15 relative or 200 halvings, rule of three, binomial, McNemar, Fisher, `newcombe_paired_score` (FR-017, Wilson limits of both marginals, phi = 0 on a zero marginal product); empty inputs per FR-008)
- [X] T019 [US3] Build and run the proportion goldens, the planted rows and the invalid cases by hand; fix the code

## Phase 5: User Story 1 - independence guard (P1)

**Goal**: AC01. **Independent test**: `governance.oracle_independence` real list clean, 6/6 planted.

- [X] T020 [US1] Extend `cmake/OracleIndependence.cmake`: rule (a) forbidden header names for every oracle; strict-folder detection; rule (b) 8+ digit literals (comments stripped, normalised) vs the FR-013 product file list minus `constants.txt`; rule (c) PROTOCOL.md fields; defect texts per contracts/independence-rules.md
- [X] T021 [US1] Register in `tests/oracles/CMakeLists.txt`: `include(.../oracles/stats_methods/Register.cmake)`; planted targets `mg_oracle_planted_header_name`, `mg_oracle_planted_constant`, `mg_oracle_planted_no_protocol` (LIST planted, EXCLUDE_FROM_ALL); pass regex of `governance.oracle_independence` 3/3 -> 6/6
- [X] T022 [US1] Extend `tests/oracles/OracleIndependenceTest.cmake`: require `target=mg_oracle_stats_methods` in the real list; count the three new planted defects by their texts; final line `6/6 planted cases detected`
- [X] T023 [US1] Reconfigure; run `governance.oracle_independence` and `oracle.stats_methods_contract` through the test token; save logs to `specs/1047-mg-1047-stats-oracle-independence-paired-exact/evidence/`

## Phase 6: Polish

- [X] T024 Targeted tests (cycle-time rule 2): `^(governance|docs)\.`, `^oracle\.`, `governance.r8_oracle_contamination`, `governance.r6_test_honesty`, through the test token, -j 4 --timeout 900; record results in `evidence/targeted-tests.txt` (ignore only the 4 known round8/integ failures)
- [X] T025 Diff check for FR-015/SC-005: `git diff --stat <base>..HEAD -- src include scripts/experiments tests/governance/r8` is empty; record in `evidence/scope.txt`
- [X] T025a (research interim item 4, FR-020) Record in `evidence/scope.txt` that `tests/oracles/stats_methods/Register.cmake` sets no compile definitions, forced includes or product include directories (grep for `target_compile_definitions`, `/FI`, `-include`, `target_include_directories` naming src/ or include/) and that the oracle opens only files named on its command line
- [X] T026 Mark PROTOCOL.md "ready for research R7 review" and note in the commit that research's second PROTOCOL review (requested in the protocol review of 2026-12-09) and the goldens-sample check are pending; report the PROTOCOL.md path to the lead

## Dependencies

- T001 (MG-1026 merge, lead's word) -> everything. T002-T013 before T014. US2 (T014-T017) before US3 (T018-T019: shares main.cpp/out). US1 T020-T022 can run in parallel with US2/US3 code (different files) but T023 needs all. Polish last.
- S18 order: this feature writes `cmake/OracleIndependence.cmake` and `OracleIndependenceTest.cmake` first; MG-1048 then MG-1049 append.

## Parallel examples

- T003-T010 (with T008a-T008c) are disjoint golden files: write in parallel.
- T020-T022 (guard) in parallel with T015/T018 (oracle code).

## Implementation strategy

MVP = US2 + the contract driver (paired goldens and tie defect); then US3; then US1 guard extension; one targeted
test run at the end.

Implementation notes (2026-12-10): T023/T024 ran through the test token. See `evidence/tests-feature.log`, `evidence/tests-gov.log` and `evidence/targeted-tests.txt`. `oracle.stats_methods_contract` and `governance.oracle_independence` passed. The governance/docs failures are all "blocked: integ link fix MG-1006/MG-1026" (mg_repo_check.exe is not linked on this branch). T026: research's second review closed S5 at 6000b4aa0 (addendum research/paper 7642e90e5). S3, the published anchors, stays open; research supplies them before the 400 USD study.
