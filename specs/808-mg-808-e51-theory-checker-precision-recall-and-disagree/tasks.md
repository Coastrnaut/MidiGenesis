# Tasks: E51 theory-checker precision, recall and disagreement (MG-808, pre-build)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/e51-result.md
**Tests**: research.r6_e51 (named in the R6-179 prompt; test-first).

## Phase 1: Setup

- [X] T001 Freeze check: `python -I scripts/experiments/freeze.py --check` passes with E51's entry sha256 231178cf...6cc1 unchanged (no entry edit)
- [X] T002 Allow tests/r6/e51/ in tools/repo_check/checks/no_python_tooling.cpp (Permanent, "tests of the E51 analysis in scripts/experiments/")

## Phase 2: Tests first (US1, US2)

- [X] T003 [US1] Write tests/r6/e51/test_e51.py: simulated studio CLI (`theory check --notes|--input`, `theory export-notes`, catalog) over a dev subset; planted outcomes: perfect product (P=R=1), a missed rule (fails, contrary), permissive control inside the passing range (not_estimable), missing commands (not_estimable); no network/process imports in the analysis
- [X] T004 [US2] Add to tests/r6/e51/test_e51.py: a planted product false positive the detector does not find (product_error), a planted reference miss (reference_error), a definition difference; disagreements.json counts; kappa on a hand-computed 2x2 table
- [X] T005 [US1] Register CTest research.r6_e51 in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_e51: OK", TIMEOUT 600; honesty-reasons entry if the checker requires it)

## Phase 3: Implementation (US1, US2)

- [X] T006 [US1] scripts/experiments/e51/analysis.py: split materialisation (SPLIT "test": validity.generate + group hash check; "dev" for tests), passage loop, product calls, match-key tallies, Wilson intervals, verdicts, controls, outcome mapping
- [X] T007 [US2] scripts/experiments/e51/analysis.py: reference in-process, brute-force detector, candidate sets, kappa with passage-cluster bootstrap, disagreement categories (labelled split and the unlabelled song set), per-rule.json and disagreements.json
- [X] T008 [US1] Dry run of the real entry on a planted root with the slot binaries in test_e51.py (bounded to two passages per rule and one song; never of record), skip line when midigenesis_ws is absent

## Phase 4: Verification

- [X] T009 Build Release through the build token and run `ctest --preset agent-ninja-release -R "^(research\.r6_e51|governance\.r6_no_python_tooling)$"`
- [X] T010 [US3] RUN OF RECORD (OPEN, pre-build): after MG-769 and MG-721 pass, run `python -I scripts/experiments/run_experiment.py E51 --bin-root <evidence build>` from a clean tree and commit docs/lab/engineering/rounds/round6/results/E-51/ (result.md, disagreements.json, manifest); compare local kappa with MG-721's validated cohen_kappa (done: the registered run of record exists, recorded by 4a638e5a2a on 2026-12-12 after MG-769 and MG-721 passed: of_record true, mock false, mode registered, exit 0, driving commit 3b30d4a9b2 clean, evidence source 3190b5597e; outcome not estimable with its reason (control inside the passing range on nine permissive rules); the frozen `mg_evidence results write` stores result.md, result.json, manifest.json and deviations.md, the disagreements and kappa inside result.json secondary; not rerun, no holdout or sealed input touched)

## Dependencies

T001-T002 -> T003-T005 -> T006-T007 -> T008 -> T009. T010 waits on MG-769, MG-721.

## Phase 5: Convergence

- [X] T011 Report cad.type precision and recall per subtype (secondary `cadence_subtypes`) in scripts/experiments/e51/analysis.py per FR-002 (partial)
- [X] T012 Report per-rule three-way agreement (candidates where product, reference and detector agree, over all candidates) in scripts/experiments/e51/analysis.py per FR-004 (partial)

## Phase 6: Convergence

- [X] T013 Resolve the evidence layout of the recorded E51 run per the spec's evidence requirement (partial): the committed registry record (4a638e5a2a, frozen `mg_evidence results write`) holds result.md, result.json (secondary.disagreements, secondary.kappa, per-rule data), manifest.json and deviations.md but no separate disagreements.json; the frozen record is not rewritten by an agent, so the lead records a wording note that the disagreements file is result.json's secondary.disagreements, or copies it from the run folder of record (lead or owner decision) -- Lead decision 2026-12-22 (reversible, owner decision 322): the frozen record is never rewritten or split; disagreements.json stays a run output and FR-004 names the result.json fields (Clarifications, Session 2026-12-22).
