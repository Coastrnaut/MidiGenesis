# Tasks: Crash-resumable pipeline journal (MG-789)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/journal.md, quickstart.md
**Tests**: requested (the four named CTest tests are the acceptance).

## Phase 1: Setup

- [x] T001 Create tests/r6/pipeline/resume/resume_common.py (planted three-entry pipeline E81, E82, E83 after E81 and E82; start run-all in the background; wait for a `PAUSED` marker; `taskkill /F /T`; resume; content root of the bundle)

## Phase 2: Foundational

- [x] T002 Add the kill point hook and the hidden options `--test-pause-at`, `--test-pause-file`, `--test-no-verify` to scripts/experiments/evidence.py (inert unless given)
- [x] T003 Route plan.json, summary.json, selfcheck.json, resume.json, bundle.zip and bundle-manifest.json through the atomic write helper in scripts/experiments/evidence.py

## Phase 3: User Story 1 - A killed run resumes to the same result (P1)

- [x] T004 [US1] Write tests/r6/pipeline/resume/test_journal_resume.py: kill after the first entry's `done`, resume, completed stages reused (no runner started), content root equals the uninterrupted reference; a finished run resumed reuses every stage; an output altered after completion re-runs that stage and later ones (named in resume.json); `--test-no-verify` reuses it
- [x] T005 [US1] Implement the journal writer (record fields per data-model "Journal record", checksum, fsync) and stage inputs hash in scripts/experiments/evidence.py
- [x] T006 [US1] Implement `run-all --resume <run-dir>` (verify records, reused prefix, removal of partial entry folders and `*.tmp`, resume.json "schema midigenesis.r6.resume.v1", reused stage status kept) in scripts/experiments/evidence.py
- [x] T007 [US1] Write tests/r6/pipeline/resume/test_journal_kill_points.py: list the reference run's kill points, take one of each kind plus seeded draws (seeds 1..56) to 60 points, kill each with taskkill /F /T, resume, content root equals the reference

## Phase 4: User Story 2 - Damaged or changed evidence is never reused (P1)

- [x] T008 [US2] Write tests/r6/pipeline/resume/test_journal_torn_record.py: torn last record (no line end; bad checksum) ignored, deviation in resume.json and run.log, its stage re-runs; damaged middle record gives outcome stale_journal with nothing run or removed
- [x] T009 [US2] Implement torn-record and stale-journal handling in scripts/experiments/evidence.py

## Phase 5: User Story 3 - No partial file is read as complete (P1)

- [x] T010 [US3] Write tests/r6/pipeline/resume/test_journal_atomic.py: pause at each `atomic:` point, kill, target absent or previous complete version, temporary file present; resume removes it (listed in resume.json) and completes; a `start` without `done` has its entry folder removed before the re-run
- [x] T011 [US3] Usage and io errors (`--resume` with `--out`, `--dry-run` or `--rerun-all`: exit 2; no journal: exit 3; a journal without plan.json re-runs the plan stage) in scripts/experiments/evidence.py

## Phase 6: Polish

- [x] T012 Register governance.r6_journal_{atomic,resume,torn_record,kill_points} in tests/r6/experiments.cmake (kill points TIMEOUT 1800 RUN_SERIAL)
- [x] T013 [P] Document `--resume` in scripts/experiments/README.md and the evidence.py docstring
- [ ] T014 Run the four tests plus the MG-786 and MG-791 tests; the run of record stays the only open item (divergence note)
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, block 1, read at cd0451833d; box left open for a re-read and the CI run): The r6_journal_* tests are retired; evidence.run_all_stopped_* (MG-5368) take their place.

## Dependencies

MG-791's bundle (content root) before T004/T007. T001-T003 → US1 → US2 → US3 → T012-T014.

## Parallel

The four test files are independent once T001 exists.

## MVP

User Story 1.

## Phase 7: Convergence

- [x] T015 Add a registry change before a resume to tests/r6/pipeline/resume/test_journal_resume.py: the plan stage re-runs (inputs differ) with every later stage (the summary records the new registry sha256), per spec Edge Cases (partial)
