# Tasks: MG-570 Regression and CI

**Input**: `specs/570-mg-570-regression-and-ci/` (spec, plan, research, data-model, quickstart). Tests are required
(constitution V): the self-test fixtures are written with the checker and the red phase recorded first.

## Phase 1: Setup

- [X] T001 Bind the feature; read `scripts/run-gates.ps1` manifest format, `scripts/ci_evidence.py` and `.github/workflows/windows-ci.yml`; list the latest recorded manifests from `.autonomy/ledger.json` (read-only)

## Phase 2: Foundational (test-first)

- [X] T002 Write the self-test (synthetic manifest, logs, ctest-list file and CI JSON in a temporary folder; one planted defect per refusal class: dirty tree, short commit, unknown commit, step exit code, log hash, missing core step, missing Release tests, missing configure, core build without core preset, missing test, extra test, list of another revision, summary count mismatch, skipped, not run, failed summary, CI failure, CI other commit, CI in progress, CI job failed, CI test step missing, no CI run, no list and no CI) in `scripts/gate_evidence_check.py`
- [X] T003 Register CTest `governance.gate_evidence` (offline `manifests` on the latest recorded gate, PASS_REGULAR_EXPRESSION "manifests: OK") and `governance.gate_evidence_negative` (`--self-test`) in `tests/CMakeLists.txt`
- [X] T004 Red phase: self-test and `manifests` before the checks exist (stub returning no findings); save `.autonomy/evidence/MG-570/red-phase.log`

## Phase 3: User Story 1 - Recorded gate genuine and complete (P1)

- [X] T005 [US1] Implement `manifests`: latest gate from ledger (run_id "YYYYMMDDTHHMMSSZ", manifest exists), 40-hex commit in history, `worktree_dirty` false, step exit 0, log exists, SHA-256 equal, required step groups with presets, test-log completeness in `scripts/gate_evidence_check.py`

## Phase 4: User Story 2 - No pass on missing tests (P1)

- [X] T006 [US2] Implement `ctest-list` (git archive to a new temp folder, configure `windows-msvc` and `windows-msvc-core`, `ctest -N` per test preset, file "revision: SHA" + "[preset]" sections) and the list comparison in `verify` (missing, extra, other revision, absent list) in `scripts/gate_evidence_check.py`

## Phase 5: User Story 3 - Hosted CI of the same commit (P1)

- [X] T007 [US3] Implement CI reading (`gh run list --workflow windows-ci --commit SHA`, newest completed, `gh run view --json ...jobs`; `--ci-json` alternative; optional `--ci-log`) and the JSON report in `scripts/gate_evidence_check.py`

## Phase 6: Polish

- [X] T008 [P] Write `docs/guides/regression-and-ci.md` (lead procedure, rules, CI scope with Qt 6.11.1, what counts as verified), research note `docs/round3/research/mg-570-regression-and-ci.md`, sources S940..S942 in `docs/research/sources.json` and `docs/research/source-register.md`; run `python -I scripts/research_check.py`
- [X] T009 Live evidence: `manifests` on the latest recorded gates, `ctest-list` at the latest gated commit, `verify --ci` for that manifest; save list, report JSON and console logs in `.autonomy/evidence/MG-570/` whatever the verdict
- [X] T010 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\."`; save log; write `.autonomy/evidence/MG-570/README.md`; commit

## Dependencies

T001 → T002/T003 → T004 → T005 → T006 → T007 → T008/T009 → T010.

## Implementation strategy

US1 alone already checks hashes and commits offline; US2 and US3 complete the acceptance ("no pass on missing tests",
hosted CI).
