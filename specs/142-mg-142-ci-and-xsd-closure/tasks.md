# Tasks: MG-142 CI and XSD closure

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ci-evidence-cli.md, quickstart.md
**Tests**: required (constitution §V).

## Phase 1: Setup

- [x] T001 Create `.autonomy/evidence/MG-142/`

## Phase 2: Foundational tests (red first)

- [x] T002 Write `tests/scripts/test_ci_evidence.py` (stdlib unittest) with JSON fixtures shaped like `gh run view --json databaseId,headSha,status,conclusion,workflowName,url,jobs`: success → evidence file with run_id, head_sha, conclusion, steps, raw_sha256; refusals for status in_progress, conclusion failure, conclusion cancelled, and head_sha ≠ `--commit` (exit 1, `REFUSED <reason>`); malformed JSON → exit 2
- [x] T003 Register `governance.ci_evidence` in `tests/CMakeLists.txt`; record the failing run to `.autonomy/evidence/MG-142/red-phase-test.log`

## Phase 3: User Story 1 - CI that runs and passes (P1) MVP

- [x] T004 [US1] Implement `scripts/ci_evidence.py` per contract (`record --run ID --commit SHA [--from-json FILE] [--out DIR]`; without `--from-json` call `gh run view ID --json ...`; output `.autonomy/evidence/MG-142/ci-run-<id>.json`)
- [x] T005 [US1] Keep `.github/workflows/windows-ci.yml` on windows-2022 + Qt 6.8.3 with `--output-on-failure` and the failure-only per-function `test_studio` diagnosis step

## Phase 4: User Story 2 - Runner-only failure fixed (P1)

- [x] T006 [US2] Read the hosted diagnosis output (`gh run view <id> --log-failed`), identify the failing `test_studio` function(s) and the Qt 6.8 vs 6.11 cause; save the excerpt to `.autonomy/evidence/MG-142/runner-diagnosis.log`
- [x] T007 [US2] Fix the cause in product code or test setup without skipping or weakening assertions; verify locally (Debug/Release) and push; wait for the hosted run to conclude successfully

## Phase 5: User Story 3 - Schema validation status explicit (P2)

- [x] T008 [US3] Record the MG-142 real-validation sub-gate: CI pass (attach `ci-run-<id>.json`) and MusicXML XSD blocked with owner action (approve obtaining musicxml.xsd 4.0 + xlink.xsd + xml.xsd under the W3C Community Final Specification Agreement); grep docs to confirm no schema-validity claim

## Phase 6: Polish

- [x] T009 Full Debug/Release/core CTest green; baseline check 136/136; commit; gate MG-142; record ledger; push

## Dependencies

T001 → T002 → T003 (red) → T004 → T005 → T006 → T007 → T008 → T009. T006/T007 depend on a hosted run completing.

## Implementation Strategy

MVP = US1 recorder + workflow; US2 makes CI green; US3 documents the remaining owner-blocked part.
