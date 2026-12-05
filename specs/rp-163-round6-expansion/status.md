# Status: RP-163 Round 6 expansion

- 2026-12-03: all eight Spec Kit skills run via the Skill tool (specify, clarify, plan, checklist, tasks, analyze,
  implement, converge). Persist step to `.specify/feature.json` and agent-context update skipped by instruction
  (`SPECIFY_FEATURE_DIRECTORY=specs/rp-163-round6-expansion`, `SPECIFY_FEATURE_NO_PERSIST=1`).
- Clarify: 5 questions resolved with documented defaults. Checklists: requirements 16/16, research-quality 26/26
  (first pass 23/26; spec fixed for CHK017, CHK019, CHK023). Analyze: 0 critical/high, 3 medium fixed.

## Blocks (T001)

a0_studio_cli, a1_evidence_pipeline, a2_autonomous_production, a3_replay_toolsafety, a4_redteam_stats,
a5_metamorphic_validity, a6_cost_critique, a8_mgl_theory, a9_agent_session_harness: all import (no a7 block exists).
a9 was included because it imports (committed by its own agent as 38ef8edd); it was not edited.

## Render and validate (T002-T003)

```
python -I docs/lab/round6/tools/build_proposal.py
blocks 9 (...), features 194, experiments 55, batches 34
python -I docs/lab/round6/tools/validate_round6.py
features 194, batches 34, experiments 55, prompt sections 194, gapped reasons 79 covered 79
errors: 0
```

## One-off checks (T004-T007)

- Features 194 (> 60): 132 build, 55 experiment, 7 research-only; 55 experiment entries; 30 themes T1-T30, none
  without a feature; 194 prompt sections, each with 8 `/speckit-` prompts.
- Autonomy: 0 features with cost other than offline, 0 blockers, 0 owner-run or human-validation wording. The only
  paid/live-local mention (R6-090) lists them as not covered by the release.
- Studio CLI: 0 experiment features without R6-061 among their transitive predecessors; plan names Round 6 evidence
  release, Full autonomy, Scriptable studio CLI and R6-061; plan summary counts equal the proposal (194/55/132/30/34).

## DOI spot-check (T008-T010)

First DOI of each block in filename order, topped up with a0's Nosek 2018 (base tables cite no DOIs). Crossref works
endpoint, DataCite fallback, DOI-only GET with a generic client name; OpenAlex not used.

| Block | DOI | Cited | Registry | Verdict |
|---|---|---|---|---|
| a0 | 10.1371/journal.pbio.1001745 | Wilson 2014 | Crossref Wilson 2014 | ok |
| a1 | 10.1126/science.1213847 | Peng 2011 | Crossref Peng 2011 | ok |
| a2 | 10.48550/arXiv.2303.17651 | Madaan 2023 | DataCite Madaan 2023 | ok |
| a3 | 10.1080/01621459.1927.10502953 | Wilson 1927 | Crossref Wilson 1927 | ok |
| a4 | 10.1177/1948550617697177 | Lakens 2017 | Crossref Lakens 2017 | ok |
| a5 | 10.1145/351240.351266 | Claessen 2000 | Crossref Claessen 2000 | ok |
| a6 | 10.18653/v1/2020.acl-main.386 | Jacovi 2020 | Crossref Jacovi 2020 | ok |
| a8 | 10.1145/1375581.1375607 | Godefroid 2008 | Crossref Godefroid 2008 | ok |
| a9 | 10.1109/PROC.1975.9939 | Saltzer 1975 | Crossref Saltzer 1975 | ok |
| a0 (top-up) | 10.1073/pnas.1708274114 | Nosek 2018 | Crossref Nosek 2018 | ok |

10/10 ok; no block edits needed.

## Ledger and boundaries (T011, T013)

- `docs/lab/round6/ledger.json`: RP-163 added (schema as RP-162), `current` and history updated.
- Changed by RP-163: the four rendered artefacts (re-rendered), `ledger.json`, `specs/rp-163-round6-expansion/`.
  No change under src/, CMake, tests/, `.autonomy/`, `docs/lab/paper/`, blocks/*.py, build_proposal.py or
  validate_round6.py. No git writes.
- Quality-gate scan: clean (two hits are pre-existing prose in inventory.md and the validator's own banned list).

## Follow-up for the research lead (not a defect in RP-163 scope)

- The plan's Deliverable paragraph (text in `build_proposal.py`, outside RP-163's edit scope) names R6-058 and R6-060
  but not R6-090 "Round 6 evidence release", the feature that actually produces `docs/round6/evidence-release/`.
  Suggest adding R6-090 to that sentence.
- The validator's theme-has-feature check covers T1-T14 only; T15-T30 were checked here by a one-off script. Suggest
  extending the range to all themes in the map.

Status: implemented, awaiting research-lead review; backlog until the owner starts Round 6.

## Independent review round (2026-12-03)
An independent read-only review of the 194-feature plan (15 ranked findings: replay arms without stored data, two CLI tables, link-rule breaks, duplicated providers/stats/key/detectors, tautological operator experiments, predecessor gaps, circular measures, hidden non-autonomy, inflated n, duplicate experiments, exit-code conflicts, oversized features, wrong paths) was applied in full: E18-E22 became readiness entries gated on the E33 replay census, new E56/R6-198 re-analyses the recorded MG-286 arms, splits R6-199..201, R6-206..211, R6-216..219, A9 retargeted to the desktop-app research session (R6-196, R6-197). Result: 210 features, 56 experiments, 38 batches, validator 0 errors.

## Independent review round 2 (2026-12-03)
Second review findings N1-N22 and round-1 leftovers applied: Qt-free studio_core host (R6-061), alias clauses removed, cadence labeller in R6-217, E40 calibration enforced (R6-127 before 25 confirmatory features; runner refusal in R6-002), E12 removed (R6-057 build-only, E31 owns B-vs-C), verdicts exit 0, single metric-card surface (R6-199), E56 acceptance/drift rules, shared R6-108 census loader for E13/E45, E42 paraphrase typology (Bhagat & Hovy 2013, doi:10.1162/coli_a_00166), not_estimable vs not_run split, validator closure + DAG gate + calibration checks. Result: 207 features, 54 experiments, 38 batches, validator 0 errors, wording scan 0.

## Reevaluation and rework (2026-12-03/04)
Three independent critiques (paper, Round 6 ideas, Spec Kit prompts) led to a rework: recorded-LLM block first (R6-220..236, E56-E66),
"Paper v2 evidence pack" deliverable, lean per-skill prompt template (shared preamble, correct spec-dir procedure, Qt-free list from
src/CMakeLists.txt; prompts.md -47% on equal tables). A fresh review of the rework (grades C/C) led to review-3 fixes: frozen evidence
build R6-230 before any registered run, machine-readable statistics contract (methods, fallback, reason-level families, moves,
support rules; Holm once in R6-090), reanalysis/check weights, new units E63 + holdout unseal R6-235, release split R6-242..244,
baseline refreshed to main 0a590456. Result: 179 features, 44 experiments, 35 batches, validator 0 errors (commit 0fff0f30).
