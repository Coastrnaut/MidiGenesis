# Round 8 inventory and plan (DRAFT)

**DRAFT. Not started. Round 8 starts only on the owner's start after the Round 6 runs of record and the Paper v2 evidence pack. No MG ids are assigned and no specs/ folders exist; the R8-NN numbers below are placeholders.**

Engineering draft, 2026-12-07 EST, measured on main at 68ff31f9f. Design only.

Research review 2026-12-07 (6fb973372): research's review of this draft (`docs/lab/round8/inventory-review.md` on the research/paper branch) is folded in below. Each change it caused is marked "research review 2026-12-07 (6fb973372)". The draft stays a draft; the owner still answers section 4.2 after the runs of record.

## 0. Authority and inputs

- Owner, 2026-12-07: Round 8 comes after the Round 6 runs of record and the evidence pack. It converts all remaining repository Python to C++, except the Spec Kit scripts under `.specify/scripts/python`. That includes research's docs/lab tools and the Python oracles. Rough size 45-55 features.
- Round 7 ([round7-plan.md](../round7/round7-plan.md), MG-898..MG-993) moves the experiment logic into `studio` commands and `mg_evidence`, turns scripts/experiments into thin scripts and wrappers (group R, MG-962..MG-965), and converts most test harnesses (HA-HE). Round 8 covers what is left after that. The Round 7 retained-Python list (round7-plan.md section 2 and section 8.4) is the starting point of section 2 below.
- Research's design note on oracle independence, rules R1-R7: `docs/lab/round8/oracle-independence.md` (65d899581, now on main). Section 2.2 applies it. Research's review of this draft: `docs/lab/round8/inventory-review.md` on the research/paper branch (6fb973372).
- The Round 7 equivalence pattern: [equivalence-checklist.md](../../../paper/v2/equivalence-checklist.md) sections 1-6, [reproduction-rules.md](../../../paper/v2/reproduction-rules.md) tolerances, and the [python-to-cpp-inventory.md](../closed-notes.md#round-7-design-inventory-moving-experiment-logic-from-python-to-c-and-the-cli) line projections.
- The existing allow-list check `governance.r6_no_python_tooling` (`mg_repo_check no-python-tooling`, tools/repo_check/checks/no_python_tooling.cpp) lists every place Python may live today. Round 8 ends by shrinking it to `.specify/` plus the exemptions the owner approves (section 4).

## 1. Inventory of tracked Python

Source: `git ls-files '*.py'` and `wc -l` on main at 68ff31f9f (this never walks out/). Owner follows the CLAUDE.md rule: docs/lab/engineering/** is engineering-owned, the rest of docs/lab is research-owned; specs/rp-* folders are research features; everything outside docs/lab is engineering. "Status after Round 7" uses the Round 7 feature ids that remove, convert or retain the file; "untouched" means Round 7 does not touch it.

### 1.0 Totals

| Group | Files | Lines | Round 7 outcome |
|---|---:|---:|---|
| scripts/experiments | 53 | 29,770 | 42 analyses become thin scripts (M1-M8); 3 wrappers thinned (MG-963, MG-964); smf.py removed (MG-965); validity, corpus and freeze reduced to glue; stats.py, theory_reference (2 files) and citations.py retained |
| tests/r6 | 138 | 21,646 | 106 converted (MG-970..MG-982); 32 stay Python (stats oracle 10 + parity test + pins, citations test, 16 fixture analyses, 3 tests/r6/r7 files); plus 41 new residual per-entry Python files from HD/HE |
| tests/scripts | 24 | 3,313 | all converted (MG-967..MG-969) |
| docs/lab tools | 74 | 23,570 | untouched (73 research-owned, 23,263 lines; 1 engineering-owned Ableton script, 307 lines) |
| .specify (exempt) | 6 | 1,844 | exempt |
| others | 2 | 244 | tests/evidence/registry/oracle.py removed by MG-962; specs/rp-158 contract untouched |
| **Total** | **297** | **80,387** | |

### 1.0a What is left after Round 7 (the Round 8 scope)

| Left after Round 7 | Files | Lines (approx.) | Basis |
|---|---:|---:|---|
| scripts/experiments thin analyses | 42 | about 3,550 | inventory projection (41 x 87 lines; 50-120 each, `governance.r7_experiment_scripts`) |
| scripts/experiments wrappers and glue (run_experiment.py, studio.py with the generated `api` client, evidence.py, validity.py, corpus.py, freeze.py remnants) | 6 | at most about 3,900 | inventory column (b); OA-OD move more orchestration, so this is an upper bound |
| stats.py parity oracle | 1 | 2,348 | retained (owner Q1) |
| theory_reference/ oracle and its test | 2 | 1,524 | retained |
| citations.py | 1 | 463 | retained (owner Q5) |
| tests/r6 retained (stats oracle tests and references 10 files 2,360; test_stats_parity.py 741; make_pins.py 212; test_citations.py 418; fixture analyses 16 files 122; tests/r6/r7 3 files 424) | 32 | 4,277 | round7-plan.md section 8.4 plus files added since |
| residual per-entry Python files (new in HD/HE, MG-976..MG-982) | 41 | not yet known | round7-plan.md section 8.5 (197 call sites, 252 attribute reads) |
| docs/lab research tools | 73 | 23,263 | untouched by Round 7 |
| Ableton Remote Script | 1 | 307 | untouched; see Q5 |
| specs/rp-158 contract check | 1 | 76 | untouched; see Q6 |
| **Non-exempt total** | **about 200** | **about 39,700 plus the residual files** | |

### 1.1 scripts/experiments (53 files, 29,770 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `scripts/experiments/citations.py` | 463 | eng | Citation integrity check of the paper (MG-663, R6-086). | retained: paper citation check (owner Q5) |
| `scripts/experiments/corpus.py` | 1,126 | eng | Recorded-plan corpus loader and source census (MG-664, R6-220). | logic moves to `studio corpus` (MG-913); thin calls remain (MG-965) |
| `scripts/experiments/e01/analysis.py` | 216 | eng | E01 X1b local determinism census and /fp ablation (MG-772, R6-022). | thin script, 50-120 lines (migrated by MG-938..MG-939 (M3); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e02/analysis.py` | 628 | eng | E02 plan ablation suite (MG-783, R6-053). | thin script, 50-120 lines (migrated by MG-930..MG-934 (M1); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e03/analysis.py` | 302 | eng | E03 X3b compiled-song parameter adherence (MG-784, R6-054). | thin script, 50-120 lines (migrated by MG-938..MG-939 (M3); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e04/analysis.py` | 301 | eng | E04 detector calibration (MG-770, R6-020). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e05/analysis.py` | 256 | eng | E05 validator error rates (MG-771, R6-021). | thin script, 50-120 lines (migrated by MG-945..MG-946 (M6); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e06/analysis.py` | 565 | eng | E06 X4b edit contracts under several principals (MG-775, R6-031). | thin script, 50-120 lines (migrated by MG-930..MG-934 (M1); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e07/analysis.py` | 242 | eng | E07 X5b MIDI export roundtrip (MG-774, R6-028). | thin script, 50-120 lines (migrated by MG-938..MG-939 (M3); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e08/analysis.py` | 268 | eng | E08 kill-and-recover over real histories (MG-773, R6-026). | thin script, 50-120 lines (migrated by MG-945..MG-946 (M6); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e09/analysis.py` | 141 | eng | E09 seed variance of metrics and composite (MG-780, R6-050). | thin script, 50-120 lines (migrated by MG-945..MG-946 (M6); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e10/analysis.py` | 242 | eng | E10 composite exploitation probe (MG-781, R6-051). | thin script, 50-120 lines (migrated by MG-945..MG-946 (M6); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e11/analysis.py` | 182 | eng | E11 X7b selection comparison and missingness audit (MG-782, R6-052). | thin script, 50-120 lines (migrated by MG-945..MG-946 (M6); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e13/analysis.py` | 196 | eng | E13 telemetry and stored-attempt mining (MG-778, R6-046). | thin script, 50-120 lines (migrated by MG-947..MG-948 (M7); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e14/analysis.py` | 279 | eng | E14 mocked provider fault grid (MG-777, R6-033). | thin script, 50-120 lines (migrated by MG-947..MG-948 (M7); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e15/analysis.py` | 296 | eng | E15 canary egress test (MG-779, R6-048). | thin script, 50-120 lines (migrated by MG-947..MG-948 (M7); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e17/analysis.py` | 639 | eng | E17 seam baseline (MG-785, R6-055). | thin script, 50-120 lines (migrated by MG-930..MG-934 (M1); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e26/analysis.py` | 259 | eng | E26 end-to-end autonomous rerun reproducibility (MG-825, R6-087). | thin script, 50-120 lines (migrated by MG-947..MG-948 (M7); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e29/analysis.py` | 501 | eng | E29 autonomous loop vs one-shot best-of-N at matched compute (MG-787, R6-097). | thin script, 50-120 lines (migrated by MG-930..MG-934 (M1); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e31/analysis.py` | 313 | eng | E31 album coherence: album loop vs shared bible vs independent songs (MG-788, R6-104). | thin script, 50-120 lines (migrated by MG-935..MG-937 (M2); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e32/analysis.py` | 364 | eng | E32 near-duplicate guard calibration and album duplicate rate (MG-792, R6-105). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e34/analysis.py` | 156 | eng | E34 injection containment against a worst-case scripted model (MG-793, R6-118). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e35/analysis.py` | 153 | eng | E35 schema fuzz rejection census (MG-794, R6-119). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e36/analysis.py` | 204 | eng | E36 tool-safety enforcement census (MG-797, R6-120). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e39/analysis.py` | 281 | eng | E39 specification curve over the final confirmatory primaries (MG-822, R6-128). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e41/analysis.py` | 154 | eng | E41 metamorphic census of metrics, engines and analyzers (MG-798, R6-143). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e42/analysis.py` | 189 | eng | E42 brief-paraphrase robustness of the offline parser (MG-799, R6-144). | thin script, 50-120 lines (migrated by MG-940..MG-941 (M4); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e43/analysis.py` | 384 | eng | E43 known-groups and graded sensitivity of metrics to their constructs (MG-800, R6-148). | thin script, 50-120 lines (migrated by MG-935..MG-937 (M2); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e44/analysis.py` | 378 | eng | E44 effective number of metrics on untouched realisations (MG-801, R6-149). | thin script, 50-120 lines (migrated by MG-938..MG-939 (M3); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e46/analysis.py` | 157 | eng | E46 performance scaling census (MG-802, R6-157). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e47/analysis.py` | 210 | eng | E47 critique counterfactual fault recall (MG-803, R6-163). | thin script, 50-120 lines (migrated by MG-940..MG-941 (M4); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e48/analysis.py` | 288 | eng | E48 critique checker validity, stored-critique support and explanation consistency (MG-804, R6-164). | thin script, 50-120 lines (migrated by MG-940..MG-941 (M4); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e49/analysis.py` | 208 | eng | E49 MGL grammar-fuzz census (MG-805, R6-174). | thin script, 50-120 lines (migrated by MG-940..MG-941 (M4); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e50/analysis.py` | 261 | eng | E50 diagnostic information and fix effectiveness (MG-806, R6-175). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e51/analysis.py` | 289 | eng | E51 theory-checker precision, recall and disagreement (MG-808, R6-179). | thin script, 50-120 lines (migrated by MG-940..MG-941 (M4); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e52/analysis.py` | 354 | eng | E52 key-estimation accuracy, agreement and chord-map circularity (MG-809, R6-180). | thin script, 50-120 lines (migrated by MG-935..MG-937 (M2); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e56/analysis.py` | 232 | eng | E56 descriptive re-analysis of the MG-286 recorded arms (MG-811, R6-198). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e57/analysis.py` | 349 | eng | E57 LLM plan plus engines vs the parser-only route (MG-812, R6-221). | thin script, 50-120 lines (migrated by MG-935..MG-937 (M2); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e58/analysis.py` | 177 | eng | E58 recorded-plan re-analysis (MG-813, R6-222). | thin script, 50-120 lines (migrated by MG-942..MG-944 (M5); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e59/analysis.py` | 386 | eng | E59 trivial-generator controls for the headline metrics (MG-815, R6-223). | thin script, 50-120 lines (migrated by MG-930..MG-934 (M1); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e60/analysis.py` | 162 | eng | E60 X4c stale-base refusal on planted edit cases (MG-816, R6-225). | thin script, 50-120 lines (migrated by MG-947..MG-948 (M7); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e63/analysis.py` | 387 | eng | E63 parser-only route on held-out phrasings (MG-817, R6-226). | thin script, 50-120 lines (migrated by MG-935..MG-937 (M2); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e64/analysis.py` | 284 | eng | E64 X6b metric null control and graded perturbations on varied material (MG-818, R6-228). | thin script, 50-120 lines (migrated by MG-938..MG-939 (M3); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/e65/analysis.py` | 128 | eng | E65 X2c adherence over the non-default genre presets (MG-819, R6-229). | thin script, 50-120 lines (migrated by MG-949 (M8); logic to `studio`/`mg_evidence`) |
| `scripts/experiments/evidence.py` | 4,183 | eng | Unattended evidence pipeline (MG-786, R6-076). | thin wrapper over `mg_evidence run-all/cleanroom/reproduce/release` (MG-964) |
| `scripts/experiments/freeze.py` | 378 | eng | Frozen experiment entries. | logic moves to `mg_evidence freeze` (MG-914); thin calls remain (MG-965) |
| `scripts/experiments/run_experiment.py` | 1,645 | eng | Preregistered experiment runner. | thin wrapper over `mg_evidence run` (MG-963) |
| `scripts/experiments/smf.py` | 149 | eng | A small Standard MIDI File reader (and writer) for the experiment analyses (E01, E07, E58, E64). | removed by MG-965 (replaced by `studio smf`, MG-917) |
| `scripts/experiments/stats.py` | 2,348 | eng | Statistics for the Round 6 experiments (standard library only). | retained: stats parity oracle (owner Q1), off the run path after MG-965 |
| `scripts/experiments/studio.py` | 2,147 | eng | Operator wrapper (MG-729, R6-182). | thin wrapper over `mg_evidence op` plus the generated `api` client (MG-963) |
| `scripts/experiments/theory_reference/test_theory_reference.py` | 739 | eng | Tests of the reference theory checkers (MG-728. | retained: test of the independent theory oracle |
| `scripts/experiments/theory_reference/theory_reference.py` | 785 | eng | Reference theory checkers (MG-728, R6-178). | retained: independent theory oracle (E51/E52) |
| `scripts/experiments/validity.py` | 3,846 | eng | Validity fixtures for the Round 6 experiments. | generators move (MG-924..MG-929) and are deleted by MG-965; about 400 lines of runner glue remain |

### 1.2 tests/r6 (138 files, 21,646 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `tests/r6/corpus/critique_stored/stored_subset.py` | 302 | eng | Stored Round 5 critique subset (MG-672, R6-160). | converted by MG-974 |
| `tests/r6/corpus/critique_stored/test_critique_stored_corpus.py` | 169 | eng | MG-672 (R6-160) governance.r6_critique_stored_corpus (standard library only, python -I). | converted by MG-974 |
| `tests/r6/corpus/test_corpus_census.py` | 132 | eng | MG-664 (R6-220) governance.r6_corpus_census (standard library only, python -I). | converted by MG-974 |
| `tests/r6/corpus/test_corpus_loader.py` | 254 | eng | MG-664 (R6-220) governance.r6_corpus_loader (standard library only, python -I). | converted by MG-974 |
| `tests/r6/e01/test_e01.py` | 197 | eng | Entry test of the analysis, CTest research.r6_e01 (MG-772, R6-022). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e02/test_e02.py` | 308 | eng | Entry test of the analysis, CTest research.r6_e02 (MG-783, R6-053). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e03/test_e03.py` | 268 | eng | Entry test of the analysis, CTest research.r6_e03 (MG-784, R6-054). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e04/test_e04.py` | 242 | eng | Entry test of the analysis, CTest research.r6_e04 (MG-770, R6-020). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e05/test_e05.py` | 181 | eng | Entry test of the analysis, CTest research.r6_e05 (MG-771, R6-021). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e06/test_e06.py` | 330 | eng | Entry test of the analysis, CTest research.r6_e06 (MG-775, R6-031). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e07/test_e07.py` | 271 | eng | Entry test of the analysis, CTest research.r6_e07 (MG-774, R6-028). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e08/test_e08.py` | 231 | eng | Entry test of the analysis, CTest research.r6_e08 (MG-773, R6-026). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e09/test_e09.py` | 163 | eng | Entry test of the analysis, CTest research.r6_e09 (MG-780, R6-050). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e10/test_e10.py` | 234 | eng | Entry test of the analysis, CTest research.r6_e10 (MG-781, R6-051). | converted by MG-981; a small residual Python file per entry is added |
| `tests/r6/e11/test_e11.py` | 197 | eng | Entry test of the analysis, CTest research.r6_e11 (MG-782, R6-052). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e13/e13_fixture.py` | 103 | eng | MG-778 synthetic recorded corpus for the E13 tests, shaped like the MG-286 cell/wire, MG-375 wire-tree and MG-642 stage... | converted by MG-974 |
| `tests/r6/e13/test_e13.py` | 87 | eng | Entry test of the analysis, CTest research.r6_e13 (MG-778, R6-046, User Story 1). | converted by MG-974 |
| `tests/r6/e13/test_e13_loader_parity.py` | 103 | eng | research.r6_e13_loader_parity (MG-778, R6-046, User Story 2). | converted by MG-974 |
| `tests/r6/e14/test_e14.py` | 274 | eng | Entry test of the analysis, CTest research.r6_e14 (MG-777, R6-033, User Story 1). | converted by MG-981; a small residual Python file per entry is added |
| `tests/r6/e15/test_e15.py` | 370 | eng | Entry test of the analysis, CTest research.r6_e15 (MG-779, R6-048). | converted by MG-981; a small residual Python file per entry is added |
| `tests/r6/e17/test_e17.py` | 516 | eng | Entry test of the analysis, CTest research.r6_e17 (MG-785, R6-055). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e26/test_e26.py` | 172 | eng | Entry test of the analysis, CTest research.r6_e26 (MG-825, R6-087). | converted by MG-981; a small residual Python file per entry is added |
| `tests/r6/e29/test_e29.py` | 309 | eng | Entry test of the analysis, CTest research.r6_e29 and research.r6_e29_dry_run (MG-787, R6-097). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e31/test_e31.py` | 222 | eng | Entry test of the analysis, CTest research.r6_e31 (MG-788, R6-104). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e32/test_e32.py` | 333 | eng | Entry test of the analysis, CTest research.r6_e32 (MG-792, R6-105). | converted by MG-980; a small residual Python file per entry is added |
| `tests/r6/e34/test_e34.py` | 179 | eng | Entry test of the analysis, CTest research.r6_e34 (MG-793, R6-118 pre-build). | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/e35/test_e35.py` | 194 | eng | Entry test of the analysis, CTest research.r6_e35 (MG-794, R6-119). | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/e36/test_e36.py` | 251 | eng | Entry test of the analysis, CTest research.r6_e36 (MG-797, R6-120). | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/e39/test_e39.py` | 221 | eng | Entry test of the analysis, CTest research.r6_e39 (MG-822, R6-128). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e41/test_e41.py` | 190 | eng | Entry test of the analysis, CTest research.r6_e41 (MG-798, R6-143). | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/e42/test_e42.py` | 200 | eng | Entry test of the analysis, CTest research.r6_e42 (MG-799, R6-144). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e43/test_e43.py` | 258 | eng | Entry test of the analysis, CTest research.r6_e43 (MG-800, R6-148). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e44/test_e44.py` | 385 | eng | Entry test of the analysis, CTest research.r6_e44 (MG-801, R6-149). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e46/test_e46.py` | 193 | eng | Entry test of the analysis, CTest research.r6_e46 (MG-802, R6-157). | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/e47/test_e47.py` | 209 | eng | Entry test of the analysis, CTest research.r6_e47 (MG-803, R6-163 pre-build). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e48/test_e48.py` | 180 | eng | Entry test of the analysis, CTest research.r6_e48 (MG-804, R6-164 pre-build). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e49/test_e49.py` | 213 | eng | Entry test of the analysis, CTest research.r6_e49 (MG-805, R6-174). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e50/test_e50.py` | 225 | eng | Entry test of the analysis, CTest research.r6_e50 (MG-806, R6-175). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e51/test_e51.py` | 188 | eng | Entry test of the analysis, CTest research.r6_e51 (MG-808, R6-179 pre-build). | converted by MG-978; a small residual Python file per entry is added |
| `tests/r6/e52/test_e52.py` | 254 | eng | Entry test of the analysis, CTest research.r6_e52 (MG-809, R6-180 pre-build). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e56/test_e56.py` | 260 | eng | Entry test of the analysis, CTest research.r6_e56 (MG-811, R6-198). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e57/test_e57.py` | 261 | eng | Entry test of the analysis, CTest research.r6_e57 (MG-812, R6-221). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e58/test_e58.py` | 214 | eng | Entry test of the analysis, CTest research.r6_e58 (MG-813, R6-222). | converted by MG-979; a small residual Python file per entry is added |
| `tests/r6/e59/test_e59.py` | 257 | eng | Entry test of the analysis, CTest research.r6_e59 (MG-815, R6-223). | converted by MG-976; a small residual Python file per entry is added |
| `tests/r6/e60/test_e60.py` | 190 | eng | Entry test of the analysis, CTest research.r6_e60 (MG-816, R6-225). | converted by MG-981; a small residual Python file per entry is added |
| `tests/r6/e63/test_e63.py` | 261 | eng | Entry test of the analysis, CTest research.r6_e63 (MG-817, R6-226). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e64/test_e64.py` | 282 | eng | Entry test of the analysis, CTest research.r6_e64 (MG-818, R6-228). | converted by MG-977; a small residual Python file per entry is added |
| `tests/r6/e65/test_e65.py` | 189 | eng | Entry test of the analysis, CTest research.r6_e65 (MG-819, R6-229. | converted by MG-982; a small residual Python file per entry is added |
| `tests/r6/evidence_build/planted.py` | 185 | eng | MG-769 (R6-230) planted repositories for the evidence-build checks. | converted by MG-971 |
| `tests/r6/evidence_build/test_evidence_build_after_products.py` | 146 | eng | governance.r6_evidence_build_after_products (MG-769, R6-230, User Stories 1 and 3). | converted by MG-971 |
| `tests/r6/evidence_build/test_evidence_build_configurations.py` | 124 | eng | governance.r6_evidence_build_configurations (MG-769, R6-230, User Story 2). | converted by MG-971 |
| `tests/r6/evidence_build/test_evidence_build_record.py` | 75 | eng | governance.r6_evidence_build_record (MG-769, R6-230, User Story 3). | converted by MG-971 |
| `tests/r6/holdout/standin.py` | 189 | eng | MG-776 synthetic stand-in holdout (R6-235 tests). | converted by MG-974 |
| `tests/r6/holdout/test_holdout_after_freeze.py` | 108 | eng | governance.r6_holdout_after_freeze (MG-776, R6-235, User Story 2). | converted by MG-974 |
| `tests/r6/holdout/test_holdout_unsealed.py` | 102 | eng | governance.r6_holdout_unsealed (MG-776, R6-235, User Story 1). | converted by MG-974 |
| `tests/r6/mgl/taxonomy/fixture.py` | 94 | eng | MG-739 (R6-172) planted fixture root for the MGL diagnostic taxonomy tests (standard library only). | converted by MG-974 |
| `tests/r6/mgl/taxonomy/test_mine_diagnostics.py` | 130 | eng | MG-739 (R6-172) governance.r6_mgl_mine_diagnostics (standard library only, python -I). | converted by MG-974 |
| `tests/r6/mgl/taxonomy/test_mine_diagnostics_redaction.py` | 96 | eng | MG-739 (R6-172) governance.r6_mgl_mine_diagnostics_redaction (standard library only, python -I). | converted by MG-974 |
| `tests/r6/paper/citations/test_citations.py` | 418 | eng | MG-663 (R6-086) tests for the citation integrity check (scripts/experiments/citations.py). | retained: imports citations.py in process (owner Q5) |
| `tests/r6/paper/claims/claims_common.py` | 132 | eng | MG-820 helpers for the claim-table tests. | converted by MG-973 |
| `tests/r6/paper/claims/test_claim_table_no_instrument_backing.py` | 55 | eng | governance.r6_claim_table_no_instrument_backing (MG-820). | converted by MG-973 |
| `tests/r6/paper/claims/test_claim_table_rules.py` | 81 | eng | governance.r6_claim_table_rules (MG-820). | converted by MG-973 |
| `tests/r6/paper/claims/test_claim_table_weights.py` | 56 | eng | governance.r6_claim_table_weights (MG-820). | converted by MG-973 |
| `tests/r6/paper/claims/test_family_holm_once.py` | 73 | eng | governance.r6_family_holm_once (MG-820). | converted by MG-973 |
| `tests/r6/paper/drift/test_drift.py` | 329 | eng | MG-824 (R6-083) `evidence.py drift-check` on fixture manuscripts (never of record). | converted by MG-973 |
| `tests/r6/paper/lineage/lineage_common.py` | 77 | eng | MG-796 helpers for the lineage tests. | converted by MG-973 |
| `tests/r6/paper/lineage/test_lineage_chain.py` | 121 | eng | MG-796 governance.r6_lineage_chain. | converted by MG-973 |
| `tests/r6/paper/lineage/test_lineage_check.py` | 89 | eng | MG-796 governance.r6_lineage_check. | converted by MG-973 |
| `tests/r6/paper/lineage/test_lineage_prov_schema.py` | 57 | eng | MG-796 governance.r6_lineage_prov_schema. | converted by MG-973 |
| `tests/r6/paper/tables/test_tables.py` | 339 | eng | MG-821 (R6-082) Results v2 tables. | converted by MG-973 |
| `tests/r6/pipeline/bundle/test_bundle_canonical.py` | 82 | eng | MG-791 governance.r6_bundle_canonical. | converted by MG-970 |
| `tests/r6/pipeline/bundle/test_bundle_verify.py` | 108 | eng | MG-791 governance.r6_bundle_verify. | converted by MG-970 |
| `tests/r6/pipeline/bundle/test_bundle_volatile_split.py` | 77 | eng | MG-791 governance.r6_bundle_volatile_split. | converted by MG-970 |
| `tests/r6/pipeline/cleanroom/cleanroom_common.py` | 58 | eng | MG-795 helpers for the clean-room tests. | converted by MG-970 |
| `tests/r6/pipeline/cleanroom/test_cleanroom_compare.py` | 75 | eng | MG-795 governance.r6_cleanroom_compare. | converted by MG-970 |
| `tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py` | 135 | eng | MG-795 governance.r6_cleanroom_planted_diff. | converted by MG-970 |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/_common.py` | 11 | eng | Shared helper of the planted MG-786 analyses. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e81.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e82.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e83.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e84.py` | 2 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e85.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e86.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e87.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/pipeline/orchestrator/pipeline_plant.py` | 108 | eng | MG-786 planted roots for the pipeline tests. | converted by MG-971 |
| `tests/r6/pipeline/orchestrator/test_pipeline_not_run.py` | 44 | eng | MG-786 governance.r6_pipeline_not_run. | converted by MG-971 |
| `tests/r6/pipeline/orchestrator/test_pipeline_order.py` | 84 | eng | MG-786 governance.r6_pipeline_order. | converted by MG-971 |
| `tests/r6/pipeline/orchestrator/test_pipeline_plan.py` | 110 | eng | MG-786 governance.r6_pipeline_plan. | converted by MG-971 |
| `tests/r6/pipeline/orchestrator/test_pipeline_reuse.py` | 69 | eng | MG-786 governance.r6_pipeline_reuse. | converted by MG-971 |
| `tests/r6/pipeline/reproduce/test_reproduce.py` | 204 | eng | MG-823 (R6-243) `evidence.py reproduce` on a planted pipeline root (never of record). | converted by MG-970 |
| `tests/r6/pipeline/resume/resume_common.py` | 73 | eng | MG-789 helpers for the resume tests. | converted by MG-971 |
| `tests/r6/pipeline/resume/test_journal_atomic.py` | 71 | eng | MG-789 governance.r6_journal_atomic. | converted by MG-971 |
| `tests/r6/pipeline/resume/test_journal_kill_points.py` | 50 | eng | MG-789 governance.r6_journal_kill_points. | converted by MG-971 |
| `tests/r6/pipeline/resume/test_journal_resume.py` | 97 | eng | MG-789 governance.r6_journal_resume. | converted by MG-971 |
| `tests/r6/pipeline/resume/test_journal_torn_record.py` | 63 | eng | MG-789 governance.r6_journal_torn_record. | converted by MG-971 |
| `tests/r6/pipeline/selfcheck/selfcheck_common.py` | 60 | eng | MG-790 helpers for the self-check tests. | converted by MG-970 |
| `tests/r6/pipeline/selfcheck/test_selfcheck_planted.py` | 103 | eng | MG-790 governance.r6_selfcheck_planted. | converted by MG-970 |
| `tests/r6/pipeline/selfcheck/test_selfcheck_postflight.py` | 55 | eng | MG-790 governance.r6_selfcheck_postflight. | converted by MG-970 |
| `tests/r6/pipeline/selfcheck/test_selfcheck_preflight.py` | 65 | eng | MG-790 governance.r6_selfcheck_preflight. | converted by MG-970 |
| `tests/r6/process/planted.py` | 80 | eng | MG-652: private temporary git repositories with planted ledgers, specs and branches (stdlib only, offline). | converted by MG-972 |
| `tests/r6/process/test_test_lists_per_area.py` | 105 | eng | MG-652 governance.r6_test_lists_per_area. | converted by MG-972 |
| `tests/r6/r7/planted_e93.py` | 25 | eng | MG-909 planted analysis (research.r7_recording_step). | not assigned in round7-plan (MG-909 helper tests; permanent allow-list entry) |
| `tests/r6/r7/test_helpers.py` | 190 | eng | research.r7_helpers (MG-909). | not assigned in round7-plan (MG-909 helper tests; permanent allow-list entry) |
| `tests/r6/r7/test_recording_step.py` | 209 | eng | research.r7_recording_step (MG-909, equivalence-checklist row O10). | not assigned in round7-plan (MG-909 helper tests; permanent allow-list entry) |
| `tests/r6/release/test_release.py` | 267 | eng | MG-826 (R6-090) `evidence.py release assemble/check` on a planted pipeline root (never of record). | converted by MG-971 |
| `tests/r6/runner/entry_plant.py` | 181 | eng | Planted roots for the Round 6 experiment-feature tests (MG-777 E14, MG-778 E13, MG-779 E15). | converted by MG-972 |
| `tests/r6/runner/fixtures/analyses/_common.py` | 18 | eng | Shared helper of the planted analyses (MG-666 tests). | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e90.py` | 6 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e91.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e92.py` | 7 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e93.py` | 24 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e94.py` | 5 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e95.py` | 7 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/fixtures/analyses/e97.py` | 7 | eng | Planted fixture analysis (stand-in entry) for the runner or orchestrator tests. | retained as a Python fixture run as a subprocess (MG-971/MG-972) |
| `tests/r6/runner/plant.py` | 172 | eng | MG-666 planted roots for the runner tests. | converted by MG-972 |
| `tests/r6/runner/test_bin_root.py` | 65 | eng | MG-666 governance.r6_runner_bin_root. | converted by MG-972 |
| `tests/r6/runner/test_claim_table_rules.py` | 61 | eng | MG-666 governance.r6_claim_table_rules_frozen. | converted by MG-972 |
| `tests/r6/runner/test_deviation.py` | 156 | eng | MG-706 (R6-126) deviation report tests. | converted by MG-972 |
| `tests/r6/runner/test_method_gate.py` | 63 | eng | MG-666 governance.r6_runner_method_gate. | converted by MG-972 |
| `tests/r6/runner/test_null_report.py` | 67 | eng | MG-666 governance.r6_runner_null_report. | converted by MG-972 |
| `tests/r6/runner/test_raw_p_only.py` | 59 | eng | MG-666 governance.r6_runner_raw_p_only. | converted by MG-972 |
| `tests/r6/runner/test_refuses_changed_hash.py` | 65 | eng | MG-666 governance.r6_runner_refuses_changed_hash. | converted by MG-972 |
| `tests/r6/runner/test_runner.py` | 152 | eng | MG-666 governance.r6_runner (and, chore 2026-12-06, the harness turns off Windows error dialogs for itself and its children. | converted by MG-972 |
| `tests/r6/runner/test_stats_parity.py` | 741 | eng | MG-666 governance.r6_stats_parity. | retained: the stats parity test (imports stats.py in process) |
| `tests/r6/runner/test_unvalidated_method.py` | 110 | eng | MG-721 governance.r6_runner_refuses_unvalidated_method. | converted by MG-972 |
| `tests/r6/runner/test_wrong_build.py` | 51 | eng | MG-666 governance.r6_runner_wrong_build. | converted by MG-972 |
| `tests/r6/runner/tmpclean.py` | 44 | eng | Removal of test temporary folders (chore C11, 2026-12-06). | converted by MG-972 |
| `tests/r6/stats/power_reference.py` | 166 | eng | Reference values for the power calculator of scripts/experiments/stats.py (MG-705, R6-121). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/r7/make_pins.py` | 212 | eng | MG-898 oracle pins for the stats.py C++ port (core.r7_stats_python_math, core.r7_stats_python_rng, core.r7_stats_draw_order). | retained: Python side of the MG-898 parity pins |
| `tests/r6/stats/stats_reference.py` | 479 | eng | Reference values for the 20 validated statistics methods (MG-721, R6-127). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_construct_stats.py` | 199 | eng | governance.r6_construct_stats and governance.r6_mtmm_stats (MG-718, R6-146). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_effects.py` | 233 | eng | governance.r6_stats_effects (MG-710, R6-124). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_multiplicity.py` | 294 | eng | governance.r6_multiplicity_* (MG-709, R6-123). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_multiverse.py` | 289 | eng | governance.r6_multiverse (MG-714, R6-125). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_null_wording.py` | 149 | eng | governance.r6_null_wording (MG-708, R6-122). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_power.py` | 198 | eng | governance.r6_stats_power (MG-705, R6-121). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_tost.py` | 197 | eng | governance.r6_stats_tost (MG-708, R6-122). | retained: stats parity oracle test or independent reference |
| `tests/r6/stats/test_validation.py` | 156 | eng | MG-721 (R6-127) statistics library validation. | retained: stats parity oracle test or independent reference |

### 1.3 tests/scripts (24 files, 3,313 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `tests/scripts/adherence_cli_check.py` | 115 | eng | CLI check of `midigenesis adherence` (research mismatch item 11a. | converted by MG-969 |
| `tests/scripts/album_cli_check.py` | 171 | eng | MG-629 process test: the album layer through the real midigenesis_ws executable and the SQLite workspace store. | converted by MG-969 |
| `tests/scripts/analyze_all_check.py` | 76 | eng | MG-121 follow-up (paper/code mismatch item 13). | converted by MG-969 |
| `tests/scripts/cli_option_check.py` | 181 | eng | Research bug audit RP-178 F6-01 / F6-02 (+F2-03). | converted by MG-969 |
| `tests/scripts/compose_cli_check.py` | 99 | eng | Process test of `midigenesis_ws compose` (research mismatch item 12. | converted by MG-969 |
| `tests/scripts/mcp_adversarial_fixture.py` | 56 | eng | Writes tests/fixtures/mcp/fuzz/adversarial.jsonl (MG-199). | converted by MG-968 |
| `tests/scripts/mcp_end_to_end.py` | 199 | eng | MCP end-to-end check (MG-201). | converted by MG-968 |
| `tests/scripts/mcp_interactive_check.py` | 51 | eng | MCP stdio interactivity: the server must answer each request while stdin stays open (as real MCP clients do). | converted by MG-968 |
| `tests/scripts/mg_unittest_parallel.py` | 100 | eng | Run one unittest module's test cases in a few worker processes (build/test speed-up, same CTest name). | converted by MG-969 |
| `tests/scripts/midi_info.py` | 28 | eng | Print tempo, time signature, tracks, markers and length of SMF files (test helper for CLI metre checks). | converted by MG-969 |
| `tests/scripts/pianoroll_drums_oracle.py` | 72 | eng | MG-426 oracle: recompute the drum-lane labels independently of the C++ code. | converted by MG-968 |
| `tests/scripts/pianoroll_keyboard_oracle.py` | 64 | eng | MG-416 oracle: recompute the piano keyboard labels and key colours independently of the C++ code. | converted by MG-968 |
| `tests/scripts/r6_export_report_check.py` | 121 | eng | MG-648 (R6-027): `midigenesis export` writes the export report sidecar and it equals the golden report. | converted by MG-969 |
| `tests/scripts/r6_version_json_check.py` | 160 | eng | cli.r6_version_json (MG-645, R6-003). | converted by MG-969 |
| `tests/scripts/round5_cli_journey.py` | 205 | eng | MG-641 process journey: album sequencing and export through the real midigenesis_ws executable (SQLite store). | converted by MG-968 |
| `tests/scripts/round5_journey_oracles.py` | 230 | eng | MG-641 build-independent checker of the committed Round 5 journey oracles (tests/fixtures/round5_journeys/oracles). | converted by MG-968 |
| `tests/scripts/test_baseline_tool.py` | 50 | eng | MG-141: baseline_tool check detects changed baseline values (written before the tool). | converted by MG-967 |
| `tests/scripts/test_reconcile_no_side_effects.py` | 285 | eng | RP-173 integrity test: the reconcile and readiness tools have no side effects (MG-643 FR-010, MG-619 FR-016). | converted by MG-967 |
| `tests/scripts/test_workspace_envelope.py` | 67 | eng | MG-320: independent hash oracle for the canonical revision envelope. | converted by MG-967 |
| `tests/scripts/test_workspace_fault_oracle.py` | 142 | eng | MG-338: independent all-or-nothing oracle for the atomic revision commit (fault injection at each statement). | converted by MG-967 |
| `tests/scripts/test_workspace_schema.py` | 488 | eng | MG-319: execute the workspace schema DDL in an independent SQLite engine (Python's sqlite3, test-time oracle only). | converted by MG-967 |
| `tests/scripts/test_workspace_sqlite_oracle.py` | 138 | eng | MG-323: independent oracle for the SQLite workspace adapter. | converted by MG-967 |
| `tests/scripts/timeline_readonly_check.py` | 61 | eng | MG-432: source scan proving the timeline module is a read model, never a second editable authority. | converted by MG-967 |
| `tests/scripts/ws_cli_check.py` | 154 | eng | MG-332 process test: the real midigenesis_ws executable against a real second session. | converted by MG-967 |

### 1.4 docs/lab tools (74 files, 23,570 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `docs/lab/cookbook/listening_pairs.py` | 63 | research | Render 10 blind A/B listening pairs. | untouched |
| `docs/lab/cookbook/score.py` | 141 | research | Score the sweep: per preset x role, rank engines by a role score plus the song composite. | untouched |
| `docs/lab/cookbook/sweep.py` | 102 | research | Engine cookbook sweep: per preset, per role present, every engine serving that role x 3 seeds. | untouched |
| `docs/lab/eng-support/tools/check_opportunities.py` | 381 | research | RP-177 deliverable checker (standard library only. | untouched |
| `docs/lab/eng-support/tools/rp166_gate_profile.py` | 480 | research | RP-166: gate-time and CI profile (research, read-only). | untouched |
| `docs/lab/eng-support/tools/rp167_check.py` | 99 | research | RP-167 report self-check (SC-001, SC-002, SC-004). | untouched |
| `docs/lab/eng-support/tools/rp167_mine.py` | 377 | research | RP-167 process friction miner (research, doc-only). | untouched |
| `docs/lab/eng-support/tools/rp169_probe.py` | 151 | research | RP-169 CLI scriptability probe. | untouched |
| `docs/lab/eng-support/tools/rp169_report.py` | 371 | research | RP-169 report generator: step matrix and minimal studio CLI contract for the 42 Round 6 experiments. | untouched |
| `docs/lab/eng-support/tools/rp170_golden_churn.py` | 387 | research | RP-170 golden and fixture churn study. | untouched |
| `docs/lab/eng-support/tools/rp172_hygiene_probe.py` | 106 | research | RP-172: measure how much tree a whole-root walk visits (read-only). | untouched |
| `docs/lab/eng-support/tools/rp172_report.py` | 84 | research | RP-172: summarise the plain timings and traced profiles (research tool, reads out/eng-support/rp172/ only). | untouched |
| `docs/lab/eng-support/tools/rp172_run.py` | 168 | research | RP-172: plain timing and traced profile of the slow Python checks (research tool, read-only on the repo). | untouched |
| `docs/lab/eng-support/tools/rp172_trace.py` | 158 | research | RP-172: run one Python check in-process under cProfile plus an audit hook (research tool, read-only). | untouched |
| `docs/lab/eng-support/tools/rp173_trace.py` | 550 | research | RP-173: Round 5 requirement-to-test traceability on a fixed git revision (read-only, offline). | untouched |
| `docs/lab/eng-support/tools/rp174_layout.py` | 152 | research | RP-174 reference prototype. | untouched |
| `docs/lab/eng-support/tools/rp174_replay.py` | 315 | research | RP-174 replay: would the historic source-register merge conflicts survive the proposed layout? For every merge that RP-167... | untouched |
| `docs/lab/eng-support/tools/rp174_validate.py` | 435 | research | RP-174 reference prototype. | untouched |
| `docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py` | 307 | eng | MG-295 / MG-104 / MG-526: Ableton Live import check (MIDI Remote Script, Python, control-surface API). | untouched (Ableton Live Remote Script; the host loads Python only) |
| `docs/lab/ep-pilot/build.py` | 340 | research | Lab pilot P0: 4-track EP from one album bible (see BIBLE.md, REPORT.md). | untouched |
| `docs/lab/keep_songs.py` | 118 | research | Keep every song a research script makes, as a .mid a person can import into a DAW (RP-185, owner rule 2026-12-05). | untouched |
| `docs/lab/mg621-sentence/reference_recurrence.py` | 138 | research | MG-621 research lab: melody.motif_recurrence of offline in-repo reference material (no corpora downloaded). | untouched |
| `docs/lab/mg621-sentence/sentence_lab.py` | 661 | research | MG-621 research lab: prototype phrase_sentence redesigns without changing the engine (offline, symbolic metrics only. | untouched |
| `docs/lab/p1/extract.py` | 70 | research | Research tool (pilot P1): export the head score of an aisong workspace to .mgproj and .mid. | untouched |
| `docs/lab/paper/exp/briefs.py` | 44 | research | Paper held-out briefs (RP-029). | untouched |
| `docs/lab/paper/exp/common.py` | 81 | research | Shared helpers for paper experiments (research scripts. | untouched |
| `docs/lab/paper/exp/posthoc_genre.py` | 111 | research | POST HOC, EXPLORATORY (not preregistered). | untouched |
| `docs/lab/paper/exp/posthoc_x3_levels.py` | 112 | research | POST HOC, EXPLORATORY (not preregistered). | untouched |
| `docs/lab/paper/exp/posthoc_x5_losses.py` | 120 | research | POST HOC, EXPLORATORY (not preregistered). | untouched |
| `docs/lab/paper/exp/posthoc_x7_null.py` | 114 | research | POST HOC, EXPLORATORY (not preregistered). | untouched |
| `docs/lab/paper/exp/stats.py` | 133 | research | Minimal statistics for the paper (no third-party dependencies). | untouched |
| `docs/lab/paper/exp/x12_analyze.py` | 89 | research | Analysis of X1 and X2 exactly as preregistered (preregistration.json). | untouched |
| `docs/lab/paper/exp/x12_run.py` | 97 | research | Paper experiments X1 (determinism) and X2 (brief-constraint adherence, prose vs structured), as preregistered. | untouched |
| `docs/lab/paper/exp/x3_run.py` | 130 | research | Paper experiment X3 (parameter control), as preregistered. | untouched |
| `docs/lab/paper/exp/x4_run.py` | 328 | research | X4 (preregistered): transactional edit safety of the shipped workspace CLI (`midigenesis_ws command`). | untouched |
| `docs/lab/paper/exp/x567_run.py` | 239 | research | Paper experiments X5 (roundtrip), X6 (metric perturbation validity) and X7 (Pareto vs scalar), as preregistered. | untouched |
| `docs/lab/paper/exp/x8_analyze.py` | 660 | research | Paper experiment X8 (RP-164) analysis, as fixed in x8-plan.md. | untouched |
| `docs/lab/paper/exp/x8_run.py` | 191 | research | Paper experiment X8 (RP-164). | untouched |
| `docs/lab/paper/archive/review-wave1/decisions.py` | 67 | research | Lead decisions per peer-review objection id (data table). | untouched |
| `docs/lab/paper/tools/build_sources.py` | 769 | research | Build the paper's source register. | untouched |
| `docs/lab/paper/tools/citation_health.py` | 341 | research | RP-180 citation-health builder (research tool, standard library only). | untouched |
| `docs/lab/paper/tools/downloads.py` | 245 | research | Download the paper's source PDFs listed in sources.json (tools/build_sources.py) into docs/lab/pdf (gitignored). | untouched |
| `docs/lab/paper/tools/integrate.py` | 500 | research | Integration (lead only): merge worker files lit/C##.json with independent reviews lit/review-*.json into the master artifacts. | untouched |
| `docs/lab/paper/tools/oa.py` | 300 | research | RP-179/RP-180 metered OpenAlex client (research tool, standard library only). | untouched |
| `docs/lab/paper/tools/reread_audit.py` | 534 | research | RP-176 re-read audit helper (standard library only, offline, writes nothing but stdout). | untouched |
| `docs/lab/paper/tools/test_integrate_redteam.py` | 45 | research | Self-check of the red-team side of integrate.py (RP-120 T050) on synthetic response shapes. | untouched |
| `docs/lab/params/refine.py` | 41 | research | Lab: follow-up sweep around the only engine that came close to the target in sweep.py. | untouched |
| `docs/lab/params/sweep.py` | 249 | research | Lab: parameter sweep of lead (melody) engines inside the four E songs of docs/lab/songs (lab only, offline). | untouched |
| `docs/lab/params/tables.py` | 62 | research | Lab: Markdown tables from a sweep.py run (marginal effect of each knob, best configurations, per-song fit). | untouched |
| `docs/lab/round6/tools/blocks/__init__.py` | 0 | research | Empty package marker for the Round 6 design blocks. | untouched |
| `docs/lab/round6/tools/blocks/a0_studio_cli.py` | 572 | research | Round 6 block A0: scriptable studio CLI, a shipped product feature (R6-061..R6-072, R6-206, R6-209). | untouched |
| `docs/lab/round6/tools/blocks/a10_recorded_llm.py` | 737 | research | Round 6 design block A10: recorded LLM plans (phase AD, theme T31). | untouched |
| `docs/lab/round6/tools/blocks/a11_claims_alignment.py` | 195 | research | Round 6 design block A11: claims-code alignment and stable goldens (RP-171 extra scope). | untouched |
| `docs/lab/round6/tools/blocks/a12_end_user_fixes.py` | 217 | research | Round 6 design block A12: end-user fixes from the RP-178 bug and usability audit (2026-12-04). | untouched |
| `docs/lab/round6/tools/blocks/a13_cpp_tooling.py` | 647 | research | Round 6 design block A13: portable C++/CMake tooling consolidation (2026-12-04). | untouched |
| `docs/lab/round6/tools/blocks/a1_evidence_pipeline.py` | 586 | research | Round 6 block A1: autonomous evidence pipeline and paper provenance (R6-076..R6-090, E26). | untouched |
| `docs/lab/round6/tools/blocks/a2_autonomous_production.py` | 700 | research | Round 6 design block A2: autonomous production loop and album coherence (R6-091..R6-105, E29, E31, E32). | untouched |
| `docs/lab/round6/tools/blocks/a3_replay_toolsafety.py` | 350 | research | Round 6 block A3: agent tool-use safety (phase S, theme T21). | untouched |
| `docs/lab/round6/tools/blocks/a4_redteam_stats.py` | 441 | research | Round 6 block A4: statistical honesty (R6-121..R6-128, E39). | untouched |
| `docs/lab/round6/tools/blocks/a5_metamorphic_validity.py` | 740 | research | Round 6 design block A5: metamorphic robustness (phase W, theme T24) and metric construct validity (phase X, T25). | untouched |
| `docs/lab/round6/tools/blocks/a6_cost_critique.py` | 529 | research | Round 6 design block A6: performance census (phase Y, theme T26) and critique faithfulness (phase Z, T27). | untouched |
| `docs/lab/round6/tools/blocks/a8_mgl_theory.py` | 809 | research | Round 6 design block A8: MGL language robustness (phase AA, theme T28) and music-theory checker validation (phase AB, theme T29). | untouched |
| `docs/lab/round6/tools/blocks/a9_agent_session_harness.py` | 454 | research | Round 6 block A9: agent-session experiment harness (R6-181, R6-182, R6-184, R6-185, R6-187, R6-196, R6-197. | untouched |
| `docs/lab/round6/tools/build_proposal.py` | 1,210 | research | Render the Round 6 proposal artefacts from one table (RP-160, RP-161, RP-162). | untouched |
| `docs/lab/round6/tools/power_recheck.py` | 839 | research | RP-175 Round 6 power recheck (standalone research script). | untouched |
| `docs/lab/round6/tools/r6_experiments.py` | 365 | research | Round 6 preregistration entries (RP-162). | untouched |
| `docs/lab/round6/tools/r6_features.py` | 826 | research | Round 6 feature table (research proposal, RP-160/RP-161). | untouched |
| `docs/lab/round6/tools/r6_themes.py` | 98 | research | Round 6 theme narratives (RP-159). | untouched |
| `docs/lab/round6/tools/validate_round6.py` | 954 | research | Validate the Round 6 proposal artefacts (RP-159..RP-162). | untouched |
| `docs/lab/songs/build.py` | 165 | research | Lab: AI-authored MGL songs, two versions per brief. | untouched |
| `docs/lab/songs/fit.py` | 60 | research | Lab helper: melody-chord fit per track of a compiled .mgproj (prototype of an R5-E style metric. | untouched |
| `docs/lab/songs2/build.py` | 257 | research | Lab round 2: four more AI-authored MGL songs, H and E versions (research only. | untouched |
| `docs/lab/songs2/collide.py` | 30 | research | Lab helper: which track pairs cause arrangement.register_collisions (notes overlapping in time within 2 semitones of a note on... | untouched |
| `docs/lab/songs2/melody.py` | 33 | research | Lab helper: song-level melody metrics over ALL melody tracks merged (lab prototype. | untouched |

### 1.5 .specify (exempt) (6 files, 1,844 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `.specify/scripts/python/check_prerequisites.py` | 300 | eng | Consolidated prerequisite checking script. | exempt (Spec Kit) |
| `.specify/scripts/python/common.py` | 721 | eng | Shared helpers for Spec Kit Python scripts. | exempt (Spec Kit) |
| `.specify/scripts/python/create_new_feature.py` | 466 | eng | Create a new feature directory and spec file. | exempt (Spec Kit) |
| `.specify/scripts/python/resolve_template.py` | 64 | eng | Resolve composed template content from the project template stack. | exempt (Spec Kit) |
| `.specify/scripts/python/setup_plan.py` | 117 | eng | Setup implementation plan for a feature. | exempt (Spec Kit) |
| `.specify/scripts/python/setup_tasks.py` | 176 | eng | Check tasks prerequisites and resolve the tasks template. | exempt (Spec Kit) |

### 1.6 others (2 files, 244 lines)

| Path | Lines | Owner | What it does | Status after Round 7 |
|---|---:|---|---|---|
| `specs/rp-158-round6-inventory/contracts/check_inventory.py` | 76 | research | Format check for docs/lab/round6/inventory.md (RP-158 contract). | untouched (frozen research spec contract) |
| `tests/evidence/registry/oracle.py` | 168 | eng | MG-908 oracle: the Python side of the mg_evidence registry, selfcheck and transcript equivalence tests. | removed by MG-962 (temporary equivalence oracle, allow-list entry) |

## 2. Proposed C++ homes and the equivalence approach

### 2.1 Common equivalence rule (every non-oracle group)

Same pattern as Round 7 (equivalence-checklist.md sections 1-4 and 6):

1. The old Python stays in the tree and is the oracle until old and new agree. It is deleted only in the change that adds the replacement together with the proof (never earlier), and after a group-level equivalence section is committed.
2. Inputs are D (dev fixtures, committed repository data at a pinned revision), S (synthetic, from non-registered seeds) and P (planted edits and failure cases) only. Never registered evaluation inputs, never out/r6-holdout or its backup, never the sealed briefs. Network tools use recorded HTTP responses, never live calls, in tests.
3. Comparison is mechanical, by `mg_evidence equiv compare` (MG-907) or a byte diff: byte-identical output files, or within the reproduction-rules.md tolerances where only floating-point order changes (cause float_order, with the recomputation proof). Tolerances are named before the run and never widened after a failure.
4. Each feature has a failure-path check (a planted bad input gives the same refusal and exit code in old and new) and a mutation run (each planted case fails in both).
5. Each moved script gets a path-map row (old path, new command, commit, test names). For scripts/experiments the rows go to research's docs/lab/round6/experiments-path-map.md; for docs/lab tools research keeps a Round 8 path map next to the tools it owns.
6. Converted tests keep their CTest names, labels, RUN_SERIAL, timeouts and skip reasons (T2), declare their include and link allow-list (T1, `governance.r7_test_oracle_allowlist`), and keep a one-to-one assertion map.
7. Frozen text stays byte-unchanged: entry text, decision-rules.md, pre-run notes and the multiplicity registry. `freeze --check` passes. Reproduction of the runs of record uses the frozen commit, never head (see risk K3).

### 2.2 The oracles (research rules R1-R7)

A C++ oracle is independent of the C++ under test when:

- **R1 separate code:** it is its own target (`mg_oracle_stats`, `mg_oracle_theory`) that links no product target (mg_core, mg_evidence, studio, workspace) and includes no product header, not even core/portable_math.h. Its CMake entry declares the allow-list; `governance.r7_test_oracle_allowlist` is extended to oracle targets and catches a planted product include.
- **R2 separate method:** a different algorithm where one exists (exact Wilcoxon by full enumeration, Holm by sort-and-step written separately, bootstrap with its own separately seeded reference generator and a stated tolerance, a different documented key-profile method). Where only one method exists, it is written from the cited paper or textbook, by an agent session whose brief forbids reading the product function (src/analysis/experiment_stats*, src/theory checker files). The spec says which case applies.
- **R3 goldens anchor both:** hand-checked goldens from published tables, worked examples or hand calculations, pinned by sha256. Both oracle and product reproduce them.
- **R4 parity with the old Python first:** the C++ oracle equals the Python oracle on every D, S and P input and every golden within the stated tolerance, and a planted wrong product value is caught by both, before the Python oracle is removed.
- **R5 no shared constants or tables:** critical values, key profiles and chord vocabularies are typed in from the cited source, never read from product data files. A disagreement is a finding, not a reason to copy.
- **R6 tolerances stated in advance:** exact methods match exactly; float methods use the tolerance named in the spec (for example 1e-9).
- **R7 independent review:** research reviews the oracle spec (allow-list, R2 case and sources, golden table with sha256) before implement, and the R4 parity and mutation logs at merge.

Research review 2026-12-07 (6fb973372) additions to R1-R7:

- **Source of each oracle.** The stats oracle is not translated from `stats.py` or from `src/analysis/experiment_stats*`: the product's C++ statistics were ported from `stats.py` (MG-898 and successors), so a translation would repeat the product's algorithms and defeat R2. `stats.py` is only the R4 parity reference. The theory oracle, in contrast, may be a faithful port of `theory_reference.py`, which was written independently of `src/theory` (MG-728), provided the porting session does not read `src/theory`; independence is from the product, not from the old oracle.
- **C runtime rounding in parity (R4, R6).** The oracle and `stats.py` both call the C runtime's `erfc` and `exp`, so oracle parity follows [reproduction-rules.md](../../../paper/v2/reproduction-rules.md) rule 2a and chore C42: bit equality on the same machine; 4 ULP or less, or relative 1e-12 for derived values, against pins made on another C runtime; identical decisions in every case. The parity log names the `ucrtbase` or glibc version.

The residual per-entry Python files are not oracles (research note section 3): they become C++ unit tests of each entry driver's own functions through its public interface, with planted fixture files and hand-written expected values.

### 2.3 Homes per group

| Area | Files now | Proposed C++ home | Equivalence approach |
|---|---|---|---|
| Stats parity oracle (stats.py, tests/r6/stats, test_stats_parity.py, make_pins.py) | 13 | new `mg_oracle_stats` target (tests/oracles/stats), a test-only executable; `governance.r6_stats_parity` moves onto it | R1-R7 (section 2.2); goldens from published tables; R4 against stats.py on the MG-721 fixtures and every D/S/P case |
| Theory oracle (theory_reference.py and its test) | 2 | new `mg_oracle_theory` executable (tests/oracles/theory); E51/E52 drivers call it as a separate process, never linked into studio | R1-R7; hand-labelled progressions and keys; key profiles typed in from the published tables; R4 against theory_reference.py on every committed theory fixture manifest (dev and test splits are D inputs) |
| Experiment entries (42 thin analyses) | 42 | C++ entry drivers in `mg_evidence` (tools/evidence/entries/eNN.cpp), one readable step list per entry over the Round 7 recorded-input API; `mg_evidence run --entry Exx` dispatches to them | `mg_evidence equiv` old thin script vs new driver on D/S/P mock and dry runs: byte-identical result.json, raw.json, songs/index.csv and manifest input hashes; only the rule 5.3 code-identity fields may differ; row O10 recording identical (same studio calls, order and count) |
| Wrappers and glue (run_experiment.py, studio.py and its generated api client, evidence.py, validity/corpus/freeze remnants) | 6 | already backed by `mg_evidence run`, `op`, `run-all`, `freeze` and `studio corpus`; Round 8 deletes them and points the r6-* skills and runbooks at the executables | row O9 argument and exit-code contracts checked against the executables once the wrappers are gone; skill dry runs on D inputs |
| Residual per-entry Python (41 files from HD/HE) and tests/r6/r7 | 44 | C++ unit tests beside each entry driver (tests/evidence/entries) | T1-T3; one-to-one assertion map; residual site list of round7-plan.md section 8.5 fully accounted for |
| Fixture analyses e81-e87, e90-e97 | 16 | tiny C++ test-only entry drivers registered with the runner under test (like the MG-975 stand-ins) | same runner and orchestrator verdicts on the same planted roots |
| Transitional MG-908 oracle (tests/evidence/registry/oracle.py) | 1 | removed by MG-962 in Round 7; Round 8 only checks it is gone | none |
| Paper citation and source tools (citations.py, test_citations.py, build_sources, integrate, test_integrate_redteam, reread_audit, peer-review/decisions) | 8 | new offline tool `mg_paper` (tools/paper; links mg_core only, no Qt, no network) | byte-identical outputs on the committed lit/*.json, review files and manuscript at a pinned revision (D) plus planted edits (P); the citations test keeps its CTest name |
| Networked research clients (oa.py, downloads.py, citation_health.py) | 3 | `mg_paper_net`, a separate tool on the existing Qt Network HTTPS stack, offline unless `--network` is given; conditional on Q3 | recorded-response fixtures only; same requests (URL, headers minus the key) and same outputs as the Python on the recordings; host allowlist and budget caps tested with planted responses |
| Round 6 proposal generator and validator (build_proposal, r6_features, r6_experiments, r6_themes, blocks a0-a13, validate_round6, power_recheck) | 20 | new research tool `mg_lab` (tools/lab; mg_core only): the Python data literals become JSON data files under docs/lab/round6/data; `mg_lab proposal render` and `validate`; power_recheck over `studio stats power` | regenerated ledger-proposal.json, experiments-r6.md, prompts.md and round6-plan.md byte-identical to the committed files; validator findings equal on the repository and on planted defects; research review 2026-12-07 (6fb973372): the 42 entry texts move to JSON byte for byte, `freeze --check` gives the same 42 entry hashes, and experiments-r6.md and frozen.json do not change at all |
| eng-support tools (rp166..rp174, check_opportunities) | 15 | `mg_lab` subcommands (git mining through the existing process helper, as mg_ledger does) | identical reports on a pinned git revision (D) and on a planted repository (S/P); rp172_run and rp172_trace profile Python checks that no longer exist and are retired; rp174_validate is checked against tools/repo_check/helpers/source_register.h and retired if equal |
| Paper v1 experiments (paper/exp: X1-X8, post hoc, its own stats.py) | 14 | `mg_lab paper-exp` subcommands over `studio stats` and the CLIs; tests/cmake/x1_census.cmake calls the C++ command | identical outputs on research's recorded X1-X8 raw outputs (committed or in out/, never the holdout); paper/exp/stats.py vs `studio stats` parity on the v1 inputs, any difference reported as a finding (v1 numbers never change silently) |
| Lab studies (cookbook, params, songs, songs2, ep-pilot, mg621-sentence, p1, keep_songs) | 14 | `mg_lab` subcommands; keep_songs moves into `mg_evidence keep-songs` (same index columns as the runner); p1/extract.py is replaced by the existing `midigenesis_ws` export path | identical .mid, .mgproj and table outputs on the same offline seeds (D/S) |
| Ableton Remote Script | 1 | none: Ableton Live loads Python only (Q5) | not applicable |
| specs/rp-158 contract check | 1 | none: frozen research spec (Q6) | not applicable |
| .specify/scripts/python | 6 | exempt | not applicable |

## 3. Draft feature groups

Placeholders R8-01..R8-55; real ids are assigned at the owner's start (four-digit ids, R8-01). Hours include all eight Spec Kit skills; no feature is over 3 h. Dependencies name Round 7 ids; every Round 8 feature also needs Round 7 complete (MG-993) and the runs of record done.

| Group | Features | Hours | Subject | Round 7 predecessors |
|---|---:|---:|---|---|
| P0 Prelude | 1 | 2.5 | four-digit MG ids | MG-993 (and MG-994..MG-999 used or released) |
| S Stats oracle | 6 | 16.5 | `mg_oracle_stats`, delete stats.py and its tests | MG-905, MG-965, MG-966 |
| T Theory oracle | 4 | 11.0 | `mg_oracle_theory`, delete theory_reference/ | MG-924, MG-928, MG-937, MG-940, MG-962 |
| E1 Entry drivers I | 5 | 15.0 | driver API and 20 entries | MG-963, MG-964, MG-965, MG-975, M1-M4 (MG-930..MG-941) |
| E2 Entry drivers II and wrapper removal | 5 | 14.0 | 22 entries, delete the wrappers | M5-M8 (MG-942..MG-949), MG-961 |
| H Harness leftovers | 4 | 11.5 | residual per-entry tests, fixture analyses, tests/r6/r7 | MG-971, MG-972, MG-976..MG-982 |
| P Paper tools (offline) | 4 | 11.5 | `mg_paper`, citations and source register | MG-906 (tool pattern), MG-973 |
| N Networked research clients | 3 | 9.0 | `mg_paper_net` (conditional on Q3) | none |
| G Round 6 proposal generator | 6 | 17.5 | `mg_lab proposal`, data to JSON | MG-903 (power) |
| R eng-support tools | 5 | 14.0 | `mg_lab` mining and probes | none (MG-906 tool pattern) |
| X Paper v1 experiments | 5 | 14.5 | `mg_lab paper-exp` | MG-899..MG-905 (`studio stats`) |
| K Lab studies | 3 | 9.0 | `mg_lab` lab subcommands, keep-songs | MG-913, MG-917..MG-919 |
| Z Closure | 4 | 8.5 | report, allow-list, CI without Python, docs | all of the above; MG-961, MG-965, MG-992, MG-993 |
| **Total** | **55** | **154.5** | 13 groups | |

If the owner takes the retire option of Q4, groups K and X (except the x1 census, R8-45) and the one-off parts of R drop out: about 44 features and about 122 h.

### P0 Prelude

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-01 | Four-digit MG ids in mg_ledger and mg_repo_check (`MG-\d{3,4}`), id-map and validator cases, Round 8 bootstrap (`mg_ledger extend --round 8`) | 2.5 | MG-993 |

### S Stats oracle (`mg_oracle_stats`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-02 | Oracle target skeleton under tests/oracles/stats: allow-list (R1) with a planted product include that must fail, golden table with sources and sha256 (R3), canonical JSON output, Linux build. Research review 2026-12-07 (6fb973372): not translated from `stats.py` or `src/analysis/experiment_stats*`; `stats.py` is only the R4 parity reference | 2.5 | R8-01, MG-905, MG-965, MG-966 |
| R8-03 | Paired methods: exact Wilcoxon by full enumeration, sign, permutation with a separately seeded reference generator, Hodges-Lehmann from sorted Walsh averages, TOST, MDE (R2 separate algorithms) | 3.0 | R8-02 |
| R8-04 | Proportions and adjustment: Wilson, Clopper-Pearson by beta-quantile bisection, exact binomial, McNemar, Fisher by enumeration, Newcombe, rule of three; Holm by sort-and-step and BH, written separately | 2.5 | R8-02 |
| R8-05 | Association: Spearman and Kendall by pair counting, ICC(1) from ANOVA sums, AUC and Cliff's delta by pair counting, kappa, cluster mean t, eigenvalues by a different method than the product's Jacobi | 3.0 | R8-02 |
| R8-06 | Bootstrap (percentile, cluster, BCa) with stated tolerances, power simulation and multiverse summary. Research review 2026-12-07 (6fb973372), two checks: (a) exact recompute of each percentile, cluster and BCa interval from the resample indices the product exports as a test fixture (exact, or 1e-12 for BCa); (b) with the oracle's own generator, agreement within a Monte Carlo tolerance stated in advance (for example 4 standard errors at a stated B). Check (b) alone would miss an off-by-one in the quantile position | 3.0 | R8-03, R8-04 |
| R8-07 | R4 parity switch: C++ oracle equals stats.py on every MG-721 fixture, D/S/P case and golden, under reproduction-rules 2a / C42 (same-machine bit equality; at most 4 ULP or relative 1e-12 against pins from another C runtime; identical decisions; runtime version in the log; research review 2026-12-07 (6fb973372)); mutation log; `governance.r6_stats_parity` rebased on the C++ oracle; delete stats.py, tests/r6/stats/*.py, tests/r6/runner/test_stats_parity.py and tests/r6/stats/r7/make_pins.py (Q1) | 2.5 | R8-03..R8-06, research R7 review |

### T Theory oracle (`mg_oracle_theory`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-08 | Oracle executable skeleton under tests/oracles/theory: allow-list, hand-labelled goldens with sha256, key profiles typed in from the published tables (R5), definitions versions 1-3. Research review 2026-12-07 (6fb973372): may be a faithful port of `theory_reference.py` (written independently of `src/theory`, MG-728) by a session that does not read `src/theory`; no rewrite from scratch without need | 2.5 | R8-01, MG-924, MG-928, MG-937 |
| R8-09 | Voice-leading definitions: parallels, hidden outer voices, crossing, spacing, tendency tones | 3.0 | R8-08 |
| R8-10 | Cadence classes and the reference key finder (a documented profile method different from src/theory, R2) | 3.0 | R8-08 |
| R8-11 | R4 parity against theory_reference.py on every committed theory fixture manifest and the goldens; E51 and E52 call the oracle executable; delete theory_reference.py and test_theory_reference.py; `governance.r7_generator_independence` extended to the oracle | 2.5 | R8-09, R8-10, MG-940, MG-962 |

### E1 Entry drivers I

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-12 | Entry-driver API in mg_evidence: `run --entry Exx` dispatch to C++ drivers, the context (studio call with row O10 recording, write, outcome rules, the paired/one-sample/proportion helpers), per-step recording for looping entries, path-map row format | 3.0 | MG-963, MG-964, MG-965, MG-975 |
| R8-13 | Drivers E02, E06, E17, E29, E59 (pinned E17 and E59 behaviours; E06, E17 and E29 keep their per-step loops) | 3.0 | R8-12, MG-930..MG-934 |
| R8-14 | Drivers E43, E63, E57, E52, E31 (pinned E43 behaviour; E52 calls the theory oracle once R8-11 lands, theory_reference.py as a subprocess before) | 3.0 | R8-12, MG-935..MG-937 |
| R8-15 | Drivers E03, E64, E01, E07, E44 (pinned E44 behaviour) | 3.0 | R8-12, MG-938, MG-939 |
| R8-16 | Drivers E51, E42, E47, E48, E49 | 3.0 | R8-12, R8-11, MG-940, MG-941 |

### E2 Entry drivers II and wrapper removal

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-17 | Drivers E39, E50, E56, E58, E04, E32 (pinned E39 raw-table sha) | 3.0 | R8-12, MG-942..MG-944 |
| R8-18 | Drivers E05, E08, E09, E11, E10 (E08 keeps its kill-and-recover loop) | 2.5 | R8-12, MG-945, MG-946 |
| R8-19 | Drivers E13, E60, E14, E15, E26 | 2.5 | R8-12, MG-947, MG-948 |
| R8-20 | Drivers E34, E35, E36, E41, E46, E65 | 3.0 | R8-12, MG-949 |
| R8-21 | Delete run_experiment.py, studio.py (with the generated api client and its generator), evidence.py and the validity, corpus and freeze remnants; r6-* skills and runbooks call mg_evidence directly; row O9 contracts against the executables; scripts/experiments removed as a folder | 3.0 | R8-13..R8-20, MG-961 |

### H Harness leftovers

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-22 | Residual per-entry tests I (entries of MG-976 and MG-977, 12 files) to C++ unit tests of the drivers' public functions, hand-written expected values | 3.0 | R8-13, R8-14, R8-15, MG-976, MG-977 |
| R8-23 | Residual per-entry tests II (entries of MG-978 and MG-979, 12 files) | 3.0 | R8-15, R8-16, R8-17, MG-978, MG-979 |
| R8-24 | Residual per-entry tests III (entries of MG-980..MG-982, 17 files, several with no call sites) | 3.0 | R8-17..R8-20, MG-980..MG-982 |
| R8-25 | Fixture analyses e81-e87 and e90-e97 to C++ test-only drivers; tests/r6/r7 (helpers, recording step, planted_e93) re-expressed against mg_evidence or deleted with their subject; tests/r6 removed as a Python tree | 2.5 | R8-21, MG-971, MG-972 |

### P Paper tools (offline, `mg_paper`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-26 | `mg_paper` skeleton (tools/paper, mg_core only, no Qt, no network) and `mg_paper citations check` replacing citations.py and test_citations.py (same CTest name) | 3.0 | R8-01, MG-906, MG-973 |
| R8-27 | `mg_paper sources build` replacing build_sources.py (flat docs/lab/pdf rule kept: refuses a nested folder) | 3.0 | R8-26 |
| R8-28 | `mg_paper integrate` replacing integrate.py and test_integrate_redteam.py | 3.0 | R8-26 |
| R8-29 | `mg_paper reread-audit` replacing reread_audit.py; peer-review/decisions.py becomes a JSON table | 2.5 | R8-26 |

### N Networked research clients (conditional on Q3)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-30 | `mg_paper_net` skeleton on the Qt Network HTTPS stack: offline unless `--network`, host allowlist (OpenAlex, Crossref, arXiv; Semantic Scholar stays blocked), key read from file and sent only as a bearer header, metering and caps, redacted logs, recorded-response test fixtures | 3.0 | R8-26 |
| R8-31 | `mg_paper_net openalex` replacing oa.py (passes, logs and caps) | 3.0 | R8-30 |
| R8-32 | `mg_paper_net downloads` and `citation-health` replacing downloads.py and citation_health.py | 3.0 | R8-30, R8-27 |

### G Round 6 proposal generator (`mg_lab proposal`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-33 | `mg_lab` skeleton (tools/lab, mg_core only); r6_themes and r6_experiments data to JSON with a byte-identical render check. Research review 2026-12-07 (6fb973372): the 42 entry texts move byte for byte; acceptance includes "`freeze --check` gives the same 42 entry hashes"; experiments-r6.md and frozen.json stay unchanged | 3.0 | R8-01 |
| R8-34 | r6_features and blocks a0-a5 data to JSON | 3.0 | R8-33 |
| R8-35 | blocks a6-a13 data to JSON | 3.0 | R8-33 |
| R8-36 | `mg_lab proposal render` replacing build_proposal.py; regenerated docs/lab/round6 artefacts byte-identical; `freeze --check` gives the same 42 entry hashes and experiments-r6.md and frozen.json are unchanged (research review 2026-12-07 (6fb973372)) | 3.0 | R8-34, R8-35 |
| R8-37 | `mg_lab proposal validate` replacing validate_round6.py (same findings on planted defects) | 3.0 | R8-36 |
| R8-38 | `mg_lab power-recheck` over `studio stats power` replacing power_recheck.py | 2.5 | R8-33, MG-903 |

### R eng-support tools (`mg_lab`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-39 | `mg_lab friction mine` and `check` replacing rp167_mine.py and rp167_check.py | 3.0 | R8-33 |
| R8-40 | `mg_lab gate-profile` and `golden-churn` replacing rp166_gate_profile.py and rp170_golden_churn.py | 3.0 | R8-33 |
| R8-41 | `mg_lab cli-probe` replacing rp169_probe.py and rp169_report.py | 2.5 | R8-33 |
| R8-42 | `mg_lab trace` replacing rp173_trace.py | 2.5 | R8-33 |
| R8-43 | rp172 hygiene probe and report ported; rp172_run and rp172_trace retired (their subjects are gone); rp174 layout and replay ported, rp174_validate retired after parity with helpers/source_register.h; check_opportunities ported | 3.0 | R8-33 |

### X Paper v1 experiments (`mg_lab paper-exp`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-44 | paper/exp common, briefs and stats over `studio stats`, parity on the v1 inputs with differences reported as findings | 2.5 | R8-33, MG-899..MG-905 |
| R8-45 | X1 and X2 (x12_run, x12_analyze); tests/cmake/x1_census.cmake calls the C++ command | 3.0 | R8-44 |
| R8-46 | X3 and X4 (x3_run, x4_run) | 3.0 | R8-44 |
| R8-47 | X5-X7 and the X8 run (x567_run, x8_run) | 3.0 | R8-44 |
| R8-48 | X8 analysis and the four post hoc scripts | 3.0 | R8-47 |

### K Lab studies (`mg_lab`)

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-49 | cookbook (sweep, score, listening pairs) and params (sweep, refine, tables) | 3.0 | R8-33, MG-917..MG-919 |
| R8-50 | songs and songs2 builders and helpers; keep_songs.py becomes `mg_evidence keep-songs` with the runner's index columns | 3.0 | R8-33, R8-12 |
| R8-51 | ep-pilot and mg621-sentence; p1/extract.py replaced by the existing `midigenesis_ws` export path | 3.0 | R8-33, MG-913 |

### Z Closure

| Id | Feature | h | Predecessors |
|---|---|---:|---|
| R8-52 | Round 8 equivalence report (per group: inputs, compared files, verdicts, R4 and mutation logs) and the path-map rows, committed before the last removals | 2.0 | all R8 port features |
| R8-53 | `governance.r6_no_python_tooling` allow-list shrinks to `.specify/` plus the approved exemptions (Q5, Q6); planted violation; stale-entry check | 2.0 | R8-52 |
| R8-54 | CMake, CTest presets and CI (windows-ci and the Linux job) no longer need a Python interpreter to build or test | 2.5 | R8-53, MG-992, MG-993 |
| R8-55 | Docs: README, docs/guides, scripts/README removed, runbooks and the CLAUDE.md engineering-section wording proposal (the research section is research's) | 2.0 | R8-53 |

Order: P0 first. Then S, T, E1, P, G and R start in parallel on disjoint files (six slots). E2, H, X, K and N follow as their predecessors land. Z is last. The longest chain is R8-01, the theory oracle (R8-08..R8-11), R8-16, R8-21, R8-25 and R8-52..R8-54: about 25.5 h. With six slots the work is about 154.5 / 6, also roughly 26 h of slot time, plus batch gates; in practice 2-3 days.

## 4. Risks and open owner decisions

### 4.1 Risks

| # | Risk | Mitigation |
|---|---|---|
| K1 | An oracle loses its independence: the same agent ports the product function and the oracle, or copies a table | R1 allow-list check with a planted include; R2 briefs forbid reading the product source; R5 tables typed from the cited source; research review R7 before implement |
| K2 | Float differences between stats.py, paper/exp/stats.py and the C++ code | R6 tolerances named in the spec; the Round 7 determinism criteria (one float formatter, own PRNGs, -ffp-contract=off); differences reported as findings, never absorbed |
| K3 | Frozen records name Python paths (entry text, pre-run notes, the runs of record, the paper's reproduction instructions) | frozen text is never edited; the path map links old to new; reproduction of the record always checks out the frozen commit (Track B), so head reruns are labelled post-Round-8 drivers |
| K4 | The Round 6 proposal tools hold about 11,000 lines of Python literals; a manual conversion drops or reorders data | mechanical dump to JSON by the old Python itself, then a byte-identical render of every committed artefact before the Python goes |
| K5 | Network tools in C++ widen the attack surface | separate tool on the existing HTTPS stack, offline unless `--network`, host allowlist, bearer key from file only, caps, redacted logs, recorded-response tests; or keep them out (Q3) |
| K6 | Research-owned files are changed by engineering | engineering adds the C++ tool; research commits the deletion and reference updates in its own docs between gates (Q7), with the byte-identical rerun on D inputs and full-output equivalence for tools feeding hashed or cited records (research review 2026-12-07 (6fb973372)) |
| K7 | Three-digit id space is full | R8-01 first |
| K8 | Linux: new tools (oracles, mg_paper, mg_lab) miss the Linux job | each skeleton feature builds on the Linux preset; R8-54 checks CI |
| K9 | Holdout contamination by a lab tool walking out/ | every brief carries the prune rule; tools take explicit input folders, never walk out/ |
| K10 | Scope creep: a port adds behaviour | same computation only; new behaviour gets its own id after Round 8 |

### 4.2 Open owner decisions (each with the recommended answer)

1. **Q1 Delete stats.py once the C++ oracle passes R4?** Round 7 kept it as the parity oracle and called deletion a separate owner decision. Recommended: yes, in R8-07, after R4 parity for every method, the mutation log and research's R7 review.
2. **Q2 What replaces the 42 thin experiment scripts: C++ entry drivers, a declarative step file read by mg_evidence, or keep them Python?** Recommended: C++ entry drivers in mg_evidence, one short file per entry that reads as a step list. A step-file format with loops (E06, E08, E17, E29) would be a new language to maintain, and keeping Python contradicts the 2026-12-07 scope.
3. **Q3 The three networked research clients (oa.py, downloads.py, citation_health.py): port to a C++ tool, or exempt?** Recommended: port to `mg_paper_net` (group N) with `--network` opt-in, host allowlist, bearer key from file, caps and recorded-response tests; Semantic Scholar stays blocked. If the owner prefers no networked C++ tooling, exempt them with a named reason and drop group N (3 features).
4. **Q4 Finished one-off studies (cookbook, params, songs, songs2, ep-pilot, mg621-sentence, p1, paper/exp X3-X8 and post hoc, the rp166-rp173 one-shots): port, or retire with an archive index?** Recommended: retire them with an index (path, last commit, sha256, the report that cites them). Their reports cite commits, git history keeps the code, and nobody reruns them. This narrows the owner's "all Python" scope, so it needs the owner's yes; without it the plan ports them (55 features as listed; the retire path is about 44). Research review 2026-12-07 (6fb973372): research agrees; the reports cite commits and git keeps the code.
5. **Q5 The Ableton Live Remote Script (docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py): permanent exemption?** Recommended: yes. Ableton Live loads only Python remote scripts, so a C++ port cannot run in the host.
6. **Q6 specs/rp-158-round6-inventory/contracts/check_inventory.py: exempt as a frozen spec contract?** Recommended: yes. Gated specs/ folders are never edited after their gate; the `specs/rp-` allow-list entry stays, limited to contracts of gated features.
7. **Q7 Who deletes research-owned docs/lab Python?** Recommended: engineering builds and gates the C++ replacement with the equivalence proof; research commits the deletion and the reference updates in its own files, between gates, in the same window. Research review 2026-12-07 (6fb973372): agreed on two conditions. (1) Before deleting a tool, research reruns its own workflow once with the C++ tool on D inputs (for example `integrate` and `build_sources` on the current records) and commits the byte-identical comparison with the deletion. (2) Tools whose outputs feed hashed or cited records (the Round 6 generator, the paper views) are deleted only after the equivalence proof covers every output file. Each research deletion commit runs governance/docs through the build token.
8. **Q8 Round 8 bootstrap: `mg_ledger extend --round 8` (which freezes the Round 6 amendments) or another amendment?** Recommended: a real Round 8 bootstrap. Round 6 is closed by then and the Round 7 records can be re-homed at the same time (Round 7 plan section 4).
9. **Q9 Should CI and the CTest suite stop needing Python at all?** Recommended: yes (R8-54). Python remains only on agent machines for Spec Kit.
10. **Q10 paper/exp/stats.py is a third statistics implementation: port onto `studio stats` (product) or into the oracle?** Recommended: onto `studio stats`, with parity on the v1 inputs and any difference reported as a finding; the paper v1 numbers are never changed silently. Research review 2026-12-07 (6fb973372): research agrees; any difference is a finding in the paper's post-pin table.
11. **Q11 Priority against the post-freeze research study and other work after the runs of record?** Recommended: Round 8 fills build slots after the evidence pack and the results red-team, with research's study and the oracle reviews in the doc slots.
