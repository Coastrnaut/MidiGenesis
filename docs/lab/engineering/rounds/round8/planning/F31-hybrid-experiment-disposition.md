# R8F31 planning note: hybrid experiment disposition and selective native behavior migration

Status: static planning only (no MG ids, no runs). Branch round8/plan-f27-f06. The 42 entries, their Python step
lists, mg_evidence entry code and the frozen bin-root are RC1 run inputs: nothing changes before X06. This note
proposes defaults; research approves each row.

## 1. Scope

R8F31 (phase 2B/5; entry 02, 03 reader seam, 46 foundation, 33/34 as needed; owner/reviewer research/evidence and
QA): inventory the 42 registered entries; keep only behavior a new corpus or study consumes; preserve attempt
lineage, artifact hash, E08 kill/restart, E17/E43 call config/program, E42 pair fields, W17 version checks and the
E51/E52 oracle consumers; retire the rest with id, last reachable commit, manifest, build and artifact refs and a
one-line reason; unchanged methods prove parity, changed methods are explicit redesigns. Historical findings (E31
B=C, E39 raw table, E44/E59 differences) stay in Git; no live redo.
Also owned here (lead, per the slot-5 planner): E41's disposition. F13 owns the metric relations E41 checks.

Acceptance references: R8F31-AC01 family coverage (every id mapped; missing blocks retirement), AC02 step loops
(E06/E17/E29 failed iteration retained), AC03 call provenance (E17/E43 config/program mismatch refused), AC04 pair
fields (E42 named refusal), AC05 by construction (E31 B=C per approved rule), AC06 recovery (E08 kill, no
duplicate send).

## 2. Current facts

- 42 entries, each in three places: scripts/experiments/eNN/analysis.py (step list, run by run_experiment.py),
  tools/evidence/entries/eNN.cpp (native analysis, `mg_evidence entry analyze`), tests (tests/r6/eNN/ old harness
  and/or r7_equiv harness, tests/evidence/entries/m3..m8). Ids: E01-E11 (no E12), E13-E15, E17, E26, E29, E31,
  E32, E34-E36, E39, E41-E44, E46-E52, E56-E60, E63-E65.
- Registration still parses Markdown headings (tools/evidence/experiments.cpp:32-37) and hashes the scripts tree
  (:57-93); entry list also in scripts/experiments/frozen.json and evidence_registry.json.
- Equivalence records: docs/lab/engineering/rounds/round7/equivalence/*.md per entry (e.g. e51.md, e56.md, e57.md),
  runner-slim.md, equivalence-report.md.
- E43 and E63 are not run in RC1 (holdout_sealed); their disposition must never open the holdout.
- MG-965 residual list tests/governance/r7/thin_wrappers_retained.txt keeps the eNN/*.py whole-file until this
  feature.

## 3. Disposition method

For each entry, one row in the shared catalog TSV (F24/F27 audit file), columns: entry id, question, RC1 status
(run / not_run / sealed), consumers (new corpus, next study, F46 kit operation, release rule, none), invariants
kept (list), retained native tests, last reachable commit + manifest sha256 + build record + artifact path in
MidiGenesis-out, disposition (retain-as-kit-operation | retain-invariant-tests-only | retire), redesign notes,
research approval, date.

Retire means: delete eNN/analysis.py, the entry-only C++ and old harnesses after (a) the row is approved, (b) the
historical refs resolve (`git cat-file -e`, manifest hash), (c) retained invariants have native tests with planted
negatives, (d) no consumer reads the entry (reader migration via F02).

## 4. Proposed defaults (research decides)

| Entry | Subject | Default | Kept invariants / reason |
|---|---|---|---|
| E01 | local determinism, /fp ablation | retain-invariant-tests-only | determinism of notes per seed (fits F27-AC06 FP checks) |
| E02 | plan ablation suite | retire | historical; runner_slim comparison done |
| E03 | parameter adherence | retain-as-kit-operation | adherence check reusable by F46/F19 |
| E04 | detector calibration | retain-invariant-tests-only | small motif-retrieval positives/negatives, AUC ties, refusal (plan §4.3) |
| E05 | validator error rates | retain-invariant-tests-only | validator negatives |
| E06 | edit contracts, several principals | retain-invariant-tests-only | AC02 step loop failure retained |
| E07 | MIDI export roundtrip | retain-as-kit-operation | export roundtrip with F11 reader |
| E08 | kill and recover | retain-invariant-tests-only | AC06 real kill/restart, no duplicate send |
| E09 | seed variance of metrics | retire | historical |
| E10 | composite exploitation probe | retire | composite score not used in Round 8 |
| E11 | selection comparison, missingness | retire | historical; missingness rule kept in kit records |
| E13 | telemetry and stored attempts | retire | historical mining |
| E14 | mocked provider fault grid | retain-invariant-tests-only | fault classes for F39 |
| E15 | canary egress | retain-invariant-tests-only | real-binary egress guard, poller, catalog no-send (plan §4.3) |
| E17 | seam baseline | retain-invariant-tests-only | AC02 loop, AC03 call config/program refusal |
| E26 | end-to-end rerun reproducibility | retain-as-kit-operation | bundle census and lineage (F46 KIT-03) |
| E29 | loop vs best-of-N | retire | AC02 loop failure test kept; comparison historical |
| E31 | album coherence | retire | AC05 B=C rule test kept; result unchanged in Git |
| E32 | near-duplicate guard | retain-as-kit-operation | duplicate check used by F20 diversity |
| E34 | injection containment | retain-invariant-tests-only | safety negatives (F39) |
| E35 | schema fuzz rejection | retain-invariant-tests-only | fuzz negatives (F10) |
| E36 | tool-safety census | retain-invariant-tests-only | tool limits negatives |
| E39 | specification curve | retire | raw table preserved in Git |
| E41 | metamorphic census | retain-invariant-tests-only (see 4.1) | metamorphic relations move to F13 |
| E42 | brief paraphrase robustness | retain-invariant-tests-only | AC04 pair field refusal |
| E43 | known-groups sensitivity (sealed) | retire without run | not run; never open holdout |
| E44 | effective number of metrics | retire | differences preserved |
| E46 | performance scaling | retire | F27 measurement replaces it |
| E47 | critique counterfactual recall | research decides | critique features may return |
| E48 | critique checker validity | research decides | corpus.py E48 pin |
| E49 | MGL grammar fuzz | retain-invariant-tests-only | parser fuzz negatives (F10) |
| E50 | diagnostic fix effectiveness | research decides | inspector work in F13 |
| E51 | theory-checker precision | retain-invariant-tests-only | oracle boundary with F34 |
| E52 | key estimation accuracy | retain-invariant-tests-only | oracle boundary with F34 |
| E56 | re-analysis MG-286 arms | retire | historical |
| E57 | LLM plan vs parser-only | retire | historical |
| E58 | recorded-plan re-analysis | retire | historical |
| E59 | trivial-generator controls | retain-as-kit-operation | negative-control baselines for release rule |
| E60 | stale-base refusal | retain-invariant-tests-only | F14 stale revision refusal |
| E63 | held-out phrasings (sealed) | retire without run | not run; never open holdout |
| E64 | metric null control | retain-invariant-tests-only | null control cases for F13 |
| E65 | adherence over genre presets | retain-as-kit-operation | genre preset adherence for F19 |

Totals of the defaults: retain-as-kit-operation 6, retain-invariant-tests-only 18, retire 15 (two of them sealed and not run), research decides 3
(counts move with research decisions; no target count).

4.1 E41. The entry checks metamorphic relations of metrics, engines and analyzers. Proposal: F31 owns the entry
row, retirement of scripts/experiments/e41, tools/evidence/entries/e41.cpp and the old harnesses
(tests/r6/e41/test_e41.py, test_e41_entry.py); F13 owns the relation definitions and their native tests. The row
closes only when each relation E41 checks has an F13 test (or a research reason to drop it).

## 5. File ownership

F31 touches: scripts/experiments/eNN/, tools/evidence/entries/, tests/r6/eNN/, tests/evidence/entries/m*,
frozen.json and evidence_registry.json entries, the catalog rows for entries. Not: kit code (F46), oracles
(F33/F34), metric relations (F13), runner wrappers (F35), CMake tiers (F27).

## 6. Test plan

AC01 crosswalk check: a CTest reads the catalog and fails if any of the 42 ids lacks a row, a disposition or a
research approval for a retired row. AC02-AC06 as native tests on dev, synthetic and planted inputs only (no
recorded paid outputs replayed as new evidence, no holdout). Historical refs verified by `git cat-file -e` and
manifest sha256 in the same test.

## 7. Risks and open questions

- Risk: retiring an entry whose code is shared (support units). Mitigation: link-level census in F05.
- Q1: Where do the historical refs live after retirement? Default: the catalog row plus the commit; no archive
  folder (owner no-archives rule).
- Q2: Do retained kit operations keep the E-id? Default no: new operation ids, with the E-id as provenance.
