# Tasks: Test-to-requirement mapping file and JUnit adapter

**Input**: Design documents from `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/trace.md, quickstart.md

**Parked**: no task starts before rc.2 and the owner's unpark, and not before MG-1171 and MG-1173; T011-T012 wait for
RP-228's criteria. Tests are the 7 planted fixtures FR-009 requires, run by `docs.py trace`; nothing in CTest.

## Phase 1: Setup

- [ ] T001 Create `manual/trace/test-map.tsv` with first line `# version 1` and the header columns configuration, test name, assertion id or `-`, requirement ids (comma-separated, MG-1171 id form), note; and `manual/trace/run.txt` (one run id line)
- [ ] T002 [P] Create the 7 planted fixtures under `manual/_env/fixtures/trace/`: `unknown-key/`, `unmapped-test/`, `unknown-id/`, `duplicate-line/`, `missing-result/` (a shard missing), `stale-result/`, `mismatch/`, each with its own `test-map.tsv`, result files, manifest and a note naming the expected finding, notice or status

## Phase 2: Foundational

- [ ] T003 Add the refusal of result files "over 50 MiB or with a document type or entity declaration" and the copy into `build/docs-inputs/derived/` to `manual/_env/docs.py` (FR-004, FR-007)
- [ ] T004 Add the reader of manifests and per-shard JUnit files into run records and test results in `manual/_env/docs.py` (data-model.md: run id, revision, configuration, tool version, shard, attempt, exit status, artifact digest)

## Phase 3: User Story 1 - One plain file says which tests verify which requirements (P1)

**Goal**: map joins to requirements. **Independent test**: fixtures `unknown-key/`, `unmapped-test/`, `unknown-id/`, `duplicate-line/`.

- [ ] T005 [US1] Implement map reading and the findings unknown-key (absent from a configuration whose results are complete), unknown-id, duplicate-line and duplicate-result, plus the unmapped-test notice, in the `trace` step of `manual/_env/docs.py` (FR-001, FR-005)
- [ ] T006 [US1] Write the requirement-to-test links for the manual under `build/manual/` from the `trace` step so requirement pages list their verifying tests (US1 scenario 1)

## Phase 4: User Story 2 - Test results show honestly (P1)

**Goal**: statuses including unavailable and stale. **Independent test**: fixtures `missing-result/`, `stale-result/`, `mismatch/`; digests unchanged.

- [ ] T007 [US2] Implement statuses passed, failed, skipped, disabled, retried, unknown, unavailable (no run, no artifacts, missing configuration or shard) and stale (run revision is not the built commit; show both revisions and commits behind) in `manual/_env/docs.py`; never show unavailable or stale as passed (FR-006)
- [ ] T008 [US2] Implement the mismatch finding (revision, configuration or source against the manifest) and stripping of absolute paths and captured output from shown text in `manual/_env/docs.py` (FR-005, FR-007)
- [ ] T009 [US2] Add the `fetch-results` step to `manual/_env/docs.py` (downloads only the run in `manual/trace/run.txt` from this repository's CI into `build/docs-inputs/run-<id>/`) and to `.github/workflows/docs-ci.yml` before `build` (FR-003)
- [ ] T010 [US2] Run `trace` on every fixture of T002 and on one real run, record each expected finding, notice or status and the before/after digests of the originals in `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/evidence.md` (SC-001, SC-002, SC-004)

## Phase 5: User Story 3 - The test-report pilot (P3)

**Goal**: decide on Sphinx-Test-Reports. **Independent test**: pilot result recorded per RP-228 criterion.

- [ ] T011 [US3] Run the Sphinx-Test-Reports pilot on the fixtures of T002 plus one real result set in a private environment built from `manual/_env/pilot-lock.txt` (exact version and wheel hash, checked by `check-lock --lock manual/_env/pilot-lock.txt`, wheels fetched only by the explicit `fetch` step), and record pass or fail per RP-228 criterion in `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/evidence.md` (FR-008, SC-005)
- [ ] T012 [US3] Only if every criterion passed: add the tool to `manual/_env/docs-lock.txt` and `manual/_env/licences.tsv` through the MG-1172 lock change rule; otherwise record "not adopted" in the same evidence file

## Phase 6: Polish and cross-cutting

- [ ] T013 Confirm the feature's diff changes no CTest registration, label, property, CMake file or test source (SC-003) and record it in `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/evidence.md`
- [ ] T014 Confirm `trace` writes nothing outside `build/` and never the ledgers (FR-010)

## Dependencies

- T001-T004 before every story. US1 and US2 both use the reader of T004; US2's T009 is needed only for docs CI runs.
  US3 waits for RP-228 and for T002.

## Parallel examples

- T002 beside T001. T011 (pilot, throwaway environment) beside T005-T008.

## Implementation strategy

MVP is US1 plus US2 on local `--results` folders; then the docs CI `fetch-results` step; then the pilot.
