# Tasks: Docs CI job

**Input**: Design documents from `specs/1173-mg-1173-docs-ci-job/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/docs-ci.md, quickstart.md

**Parked**: no task starts before rc.2 and the owner's unpark, and not before MG-1171 and MG-1172 are done. Tests are
the planted fixtures FR-007 requires, run by the docs job itself; nothing is registered in CTest.

## Phase 1: Setup

- [ ] T001 Write the plain lists `manual/_env/inputs.txt` (one path prefix per line; `out/`, `.claude/`, any path holding `holdout` and credential files always refused), `manual/_env/independence-scan.txt`, `manual/_env/independence-words.txt` (starts-with `manual/`, starts-with `manual\`, contains `}/manual/`, contains `_env/docs.py`, contains `docs-ci`) and `manual/_env/independence-allowed.txt` (file, exact line, reason)
- [ ] T002 [P] Create the 5 planted fixtures under `manual/_env/fixtures/ci/`: `product-reads-manual/`, `gate-runs-docs/`, `page-outside-allowlist/`, `broken-ref/`, `metamodel-break/`, each with a note naming the check it must fail (FR-007)

## Phase 2: Foundational

- [ ] T003 Add the finding output `<check>: <file>:<line or record id>: <plain message>` and exit codes 0/1/2 shared by the new steps in `manual/_env/docs.py` (contracts/docs-ci.md, FR-011)

## Phase 3: User Story 1 - A documentation change is checked on its own (P1)

**Goal**: warnings as errors, rules, offline references. **Independent test**: quickstart steps 1-3.

- [ ] T004 [US1] Turn warnings into errors in the `build` step and add the `rules` step (runs the MG-1171 rule check) in `manual/_env/docs.py` (FR-002, FR-003)
- [ ] T005 [US1] Add the `refs` step (pages, anchors, record ids, offline) in `manual/_env/docs.py` (FR-004)
- [ ] T006 [US1] Create `.github/workflows/docs-ci.yml` with job `docs` running, in order: check-lock, no-compiler check, build (with outbound network blocked for that step), rules, refs, inputs, independence, measure, then each planted fixture expected to fail; triggers as in the contract; and the non-required job `link-audit` (FR-001, FR-004, FR-009)
- [ ] T007 [US1] Add `manual/**` to the ignored paths of `.github/workflows/windows-ci.yml`, `linux-ci.yml` and `macos-ci.yml` (one line each) and list each line in `manual/_env/independence-allowed.txt` (FR-010)

## Phase 4: User Story 2 - The product never depends on the manual (P1)

**Goal**: independence check. **Independent test**: quickstart steps 4 and 6.

- [ ] T008 [US2] Add the `independence` step in `manual/_env/docs.py`: read files on the scan list, split lines into pieces at spaces, quotes, brackets, commas, semicolons and equals signs, apply the rules of `independence-words.txt`, skip allowed mentions; no regular expressions (FR-006)
- [ ] T009 [US2] Run `independence` on the real tree and on `product-reads-manual/` and `gate-runs-docs/`; record 0 real findings (including no false finding for `named/manual/bad` and `check_claims_docs.py`) and the two planted failures in `specs/1173-mg-1173-docs-ci-job/evidence.md` (SC-002, SC-003)

## Phase 5: User Story 3 - Only allowed inputs are read (P2)

**Goal**: input allowlist. **Independent test**: `page-outside-allowlist/` fails.

- [ ] T010 [US3] Add the `inputs` step in `manual/_env/docs.py` that fails on a page including a path outside `inputs.txt` or an always-refused path (FR-005)

## Phase 6: User Story 4 - Build time and memory against a budget (P3)

**Goal**: measures and verdict. **Independent test**: quickstart step 5.

- [ ] T011 [US4] Add the `synth --records N` and `measure` steps in `manual/_env/docs.py`; `measure` writes record count, cold seconds, warm seconds, peak MiB and "within budget" or "over budget, review" to the job summary and never fails the job (FR-008)
- [ ] T012 [US4] Record the first 2,000-record measurement from a default-branch run in `specs/1173-mg-1173-docs-ci-job/evidence.md` (SC-004)

## Phase 7: Polish and cross-cutting

- [ ] T015 Record in `specs/1173-mg-1173-docs-ci-job/evidence.md` that each of the 5 planted fixtures of `manual/_env/fixtures/ci/` failed its own check in the first green docs job run, naming the planted file (SC-002)
- [ ] T013 Compare the product workflows' job and step lists before and after and record that only the ignored-path line changed (SC-005) in `specs/1173-mg-1173-docs-ci-job/evidence.md`
- [ ] T014 Confirm no CMake file, CTest registration, preset or `cmake/gate.cmake` changed in the feature's diff (FR-010) and record it in `specs/1173-mg-1173-docs-ci-job/evidence.md`

## Dependencies

- T001-T003 before every story. T006 needs T004, T005, T008, T010, T011 (the workflow runs their steps); write it last
  in US1 or update it as each step lands. US2, US3 and US4 are independent of each other.

## Parallel examples

- T002 beside T001. T008, T010 and T011 touch different parts of `docs.py`; run them one after another, or split the
  steps into separate small modules beside `docs.py` if they are built in parallel.

## Implementation strategy

MVP is US1 plus US2 (the job is green and the product cannot depend on the manual); then US3 inputs; then US4 measures.
