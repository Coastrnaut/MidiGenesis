# b18: callers of the mislabelled "Newcombe method 10" paired interval

Doc-only audit for rulings §36 (rulings-2026-12-10.md:678-704). Outcome-blind: no run output folder was opened and no
RC1 result value is stated here. Holdout paths were excluded from every search.

Refs searched: frozen build `3190b5597` and current `main` (`1c5fcbf2a`). Code under scripts/, src/, include/ and
tools/ is identical between the two (`git diff --stat 3190b5597 main -- scripts tools src include` is empty), so each
code row holds at both refs. Research protocols that live only on `research/paper` (HEAD) are marked "HEAD". Round 8
branches were checked only for the stats oracle (section 5).

Search terms: `paired_risk_difference`, `pairedRiskDifference`, `newcombe_paired_score`, `tost_paired_proportions`,
`proportion_test`, `stats proportion`, `newcombe`, `method 10`, `method 8`, `phi`, with pathspec
`':(exclude,icase)*holdout*'`.

## 1. Answer in short

- No RC1 registered analysis calls the function. None of the 40 offline entries, RP-031 stage 2 or R-1..R-6 uses it.
- The package refuses it as a registered method. It is listed as not validated, and a test checks that no entry names
  it.
- One study in the RC1 window relies on the same formula: MIDI lane T1 (exploratory, frozen binary, "not evidence").
  Its protocol says "method 10". Its interval was computed by research's own script with plain phi (method 8). That is a
  mislabel to disclose (rulings §36 item 3).
- Post-RC1 protocols (T1b, RR, O, the 400 USD study) name method 10. The Round 8 stats oracle on
  `round8/integ-next` computes plain phi too and labels it method 10. So the oracle cannot catch the error.

## 2. Code: definitions and direct callers (3190b5597 = main)

| file:line | what | caller of the paired function? | says "method 10"? |
|---|---|---|---|
| scripts/experiments/stats.py:560-578 | `paired_risk_difference` definition, method id `newcombe_paired_score` | definition | yes, docstring line 562: "method 10; plain phi" (mislabel) |
| scripts/experiments/stats.py:784-790 | `tost_paired_proportions` calls `paired_risk_difference` at 0.90 and 0.95 | yes (internal) | names the function only ("Newcombe's paired score") |
| scripts/experiments/stats.py:1931-1936, 2257 | validation note: Newcombe intervals not validated; "an entry naming them is refused" | guard | no |
| scripts/experiments/validated_methods.json:332, 334 | `not_validated`: "newcombe intervals (risk_difference, paired_risk_difference)", `tost_paired_proportions` | guard | no |
| scripts/experiments/README.md:153 | package description | text only | yes: "Newcombe paired score, method 10, plain phi" (mislabel) |
| scripts/experiments/run_experiment.py:898-900 | `proportion_test` helper; paired form (a, b, c, d) goes to `studio stats proportion` | helper with no caller (no eNN script calls it) | no |
| scripts/experiments/studio.py:1296-1300 | `stats_proportion` client wrapper | wrapper; no experiment caller found | no |
| include/midigenesis/analysis/experiment_stats.h:216 | `pairedRiskDifference` declaration | declaration | no |
| src/analysis/experiment_stats_proportion.cpp:220-242 | C++ port, plain phi, method id `newcombe_paired_score` | definition | no number in code; same formula |
| src/analysis/experiment_stats_validate.cpp:463-464 | not-validated list (C++ port of the guard) | guard | no |
| src/cli/studio_stats.cpp:329-344 | `studio stats proportion`, paired form, sets `risk_difference` from `pairedRiskDifference` | the only C++ caller | no |
| src/cli/studio_stats.cpp:405 | output schema text | text only | names the function |
| tools/evidence/** | mg_evidence entries | no caller; no Newcombe code at all | n/a |
| scripts/experiments/eNN/analysis.py | entry scripts | no caller (no `proportion_test`, no `paired_risk_difference`) | n/a |

Not affected, for the record: `risk_difference` and `newcombe_halfwidth` are the independent-proportions method 10
(Stat Med 17:873-890). `risk_difference` is checked against that paper's Table II (tests/r6/stats/test_effects.py:102-105).
The entries that test paired binary data use exact McNemar only: E10 (tools/evidence/entries/e10.cpp:426), E29
(e29.cpp:826), E32 (e32.cpp:726), E50 (e50.cpp:637), E52 (e52.cpp:558).

## 3. Tests and pinned captures (3190b5597 = main)

| file:line | relation | note |
|---|---|---|
| tests/r6/stats/test_effects.py:122-133 | hand check of `paired_risk_difference` | uses the same plain phi, so it cannot catch the mislabel (rulings §36) |
| tests/r6/stats/test_effects.py:184-185 | guard: no entry may name BCa or a Newcombe interval as a method | this is why no RC1 entry can use it |
| tests/r6/stats/test_tost.py:138 | `tost_paired_proportions` check | inherits plain phi |
| tests/r6/runner/test_stats_parity.py:372 | Python vs C++ parity of the paired row | parity only; both sides plain phi |
| tests/r6/stats/r7/captures/proportion-paired.json:39-43, proportion-paired-c0.json, proportion-paired-empty.json | pinned C++ captures, method `newcombe_paired_score` | frozen parity pins; rulings §36 item 4 keeps these numbers |
| tests/fixtures/runtime-pins/{glibc-2.39,glibc-2.43,libsystem_m-macos-27}/stats-captures/proportion-paired*.json | platform pins of the same row | same |
| tests/evidence/entries/m9/real/help.json:24616 | CLI help capture | text only |
| docs/lab/reference/cli/command-catalog.md:17574 | CLI catalog | text only, names the function |

## 4. Registered texts and protocols

| file:line | ref | entry / study | class | wording |
|---|---|---|---|---|
| scripts/experiments/frozen.json | 3190b5597, main | all RC1 offline entries | RC1 registered | no Newcombe, no paired proportion method |
| scripts/experiments/multiplicity_registry.json | 3190b5597, main | RC1 families | RC1 registered | no Newcombe |
| docs/lab/round6/experiments-r6.md | 3190b5597, main | E01..E65 | RC1 registered | no Newcombe |
| docs/lab/paper/v2/rp031-protocol.md | 3190b5597, HEAD | RP-031 stages 1-2 | RC1 registered | no Newcombe, no paired proportion interval |
| docs/lab/paper/v2/paid-supplement-draft.md, paid-supplement-row-draft.md | 3190b5597, HEAD | R-1..R-6 | RC1 registered | no Newcombe |
| docs/lab/paper/preregistration.json:12 | 3190b5597, main, HEAD | paper v1 (X1-X7, pin 6e97dd06) | v1 preregistration, not RC1 | "difference with Newcombe interval", no method number |
| docs/lab/research-review-audit/midi-lane-studies-protocol.md:38-40 | HEAD | T1 (MIDI lane, frozen 3190b5597) | RC1-window exploratory study, not evidence | yes: "Newcombe 1998, method 10" (mislabel to disclose) |
| research/paper:docs/lab/research-review-audit/t1-report.md:28-29 | HEAD | T1 report | RC1-window exploratory | yes: "method 10"; line 29 says research's own script computed it. b11 shows plain phi. Mislabel. |
| docs/lab/research-review-audit/steer13/s2-midi-lane.md:39 | HEAD | T1 summary | text only | "90% Newcombe", no number; carries the method-8 interval |
| docs/lab/research-review-audit/rr-replication-protocol.md:26, 63 | HEAD | RR-1 | post-RC1 | yes: "method 10"; line 26 restates the T1 method-8 interval |
| docs/lab/paper/deviations.md:263 (item 45); docs/lab/paper/v2/deviation-log.md:177 | main | RR | post-RC1 | "90% paired Newcombe", no number |
| docs/lab/research-review-audit/t1b-protocol.md:58, 86 | HEAD | T1b | post-RC1 | yes: "method 10" |
| docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md:30, 79 | HEAD | O | post-RC1 | yes: "method 10, as published" |
| docs/lab/research-review-audit/steer13/s3-optimised-build-O.md:20 | HEAD | O | post-RC1 | yes: "method 10" |
| research/paper:docs/lab/research-review-audit/tool-use-pilot-feasibility.md:33 | HEAD | tool-use pilot | post-RC1 | "Newcombe 90%, as O" |
| docs/lab/research-review-audit/agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md:26-37, 175, 189, 360, 422, 462 | HEAD | T1b, RR, O analysis prep | post-RC1 | yes: "method 10"; line 32 sets plain phi (superseded by §36) |
| docs/lab/research-review-audit/study400-exploratory-design.md:92-93, 684-685 | HEAD | 400 USD study | post-RC1 | yes: "method 10, no continuity correction" (ambiguous, a8 N1) |
| docs/lab/research-review-audit/agents-1210b/b2-study400-tools-design.md:74-80 | HEAD | 400 USD study | post-RC1 | yes: method 10 with corrected phi, method 8 as sensitivity (matches §36) |
| docs/lab/research-review-audit/study400-readiness.md:83; rev14-new-study-protocol-draft.md:445; rev10-fidelity-and-oracles.md:390; r8-oracle-coverage-ruling.md:54 | HEAD | 400 USD study, oracle | post-RC1 | yes: "method 10, no CC" |
| docs/lab/research-review-audit/r8-oracle-protocol-review-2.md:15, 97 | HEAD | oracle review | post-RC1 | yes: says the oracle's `newcombe_paired_score` is method 10 (not true, see section 5) |
| research/paper:docs/lab/research-review-audit/rev-redteam-fix-log-b.md:29 | HEAD | product audit | text only | says the C++ function is "with the phi correction". Wrong: it is plain phi. Needs a correction note. |

## 5. Round 8 stats oracle (post-RC1)

- `round8/integ-next` (f87fdf48f): tests/oracles/stats_methods/proportion.cpp:145-176, `newcombePairedScore`. The
  comment says "Newcombe 1998, method 10". The code uses plain phi, `(a d - b c) / sqrt(product)`, and is fixed at 95%
  (`kZ975`).
- Its goldens, tests/oracles/stats_methods/contract/goldens/newcombe_paired_score.json, say "method 10" in the
  working text but hold plain-phi values (for example the (7,0,0,3) row has phi = 1; method 10 gives a smaller phi).
- So the oracle agrees with the product by repeating the same mislabel. It is not an independent check of method 10.
  This blocks the 400 USD study's oracle row until fixed. It is a mislabel in a Round 8 test file, not in any frozen
  file. `round8/integ` has no oracle files.

## 6. Paper

- main, docs/lab/paper/manuscript.md:1602, 1646, 1766, 1783 (v1 text, moved to technical-report.md:673, 720, 851, 886
  on HEAD); deviations.md:68-77 (item 11); experiments.md:56-57. These are paper v1 post hoc intervals from
  docs/lab/paper/exp/posthoc_genre.py:22-40. That script applies the corrected phi (`max(num - n/2, 0)` when num > 0).
  It is true method 10 and is **not affected**.
- HEAD docs/lab/paper/manuscript.md (v2) and docs/lab/paper/v2/*: no Newcombe text and no method number. Nothing to
  change yet. The statistical methods text, when written, must use the §36 wording.

## 7. RC1 entries affected

| RC1 item | uses the paired function or formula? | registered text says "method 10"? | action |
|---|---|---|---|
| 40 offline entries (E01..E65 in frozen.json) | no; refused by the not-validated guard (test_effects.py:184-185) | no | none |
| E10, E29, E32, E50, E52 (paired binary data) | no; exact McNemar only | no | none |
| RP-031 stage 2 | no | no | none |
| R-1..R-6 supplement | no | no | none |
| Quiet-window entries E06, E29, E41, E46, E49 | no | no | none |
| E43, E63 | not run (holdout sealed) | no | none |
| MIDI lane T1 (frozen binary; exploratory, not evidence) | yes: same plain-phi formula, research's own script | yes (midi-lane-studies-protocol.md:40, t1-report.md:28) | disclose; re-report as §36 item 3 |
| MIDI lane T2 (reserve build) | no; percentile bootstrap | no | none |

Counts: RC1 registered analyses affected 0. RC1-window exploratory studies affected 1 (T1). Post-RC1 studies naming
method 10: 5 (T1b, RR, O, tool-use pilot, 400 USD study). Code sites: 2 definitions, 1 internal caller
(`tost_paired_proportions`), 1 C++ CLI caller, 0 experiment callers. Text mislabels "method 10" on plain phi: 3 code-side
(stats.py:562, README.md:153, oracle proportion.cpp:146) plus the oracle goldens, and 2 T1 texts.

## 8. Draft disclosure item (no result values)

> **Paired Newcombe interval: method 8 computed, labelled method 10.** The package function `paired_risk_difference`
> (scripts/experiments/stats.py:560-578) and its C++ port `pairedRiskDifference`
> (src/analysis/experiment_stats_proportion.cpp:220-242) at the frozen build 3190b5597 compute Newcombe's (1998, Stat
> Med 17:2635-2650) method 8, the score interval with a plain phi. The code and its README call it method 10, which uses
> a continuity-corrected phi. No registered RC1 analysis uses this function: the package marks it not validated and
> refuses any entry that names it, and no offline entry, RP-031 stage or R-1..R-6 block calls it. The MIDI lane study T1
> (exploratory, not evidence) registered method 10, but its interval was computed with the plain phi. T1 is re-reported
> with method 10, and the method-8 interval is shown beside it. T1's verdicts do not change. The frozen function and its
> pinned outputs are left unchanged. The function will be relabelled method 8, and a separate method-10 function with
> published golden rows will be added after the runs. Every post-RC1 analysis (T1b, RR, O and the 400 USD study) uses
> method 10, with method 8 as a sensitivity row. The Round 8 stats oracle had the same mislabel and is corrected before
> it is used as a check.
