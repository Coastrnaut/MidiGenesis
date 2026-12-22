# Tasks: Storage faults during saves (MG-2459, extends MG-350)

**Input**: `specs/2459-mg-2459-extends-mg-350-disk-failure-handling/` (plan.md, spec.md, research.md, data-model.md,
contracts/fault-text.md, quickstart.md). Tests are requested by the acceptance (`backlog.r8_186.ac01..ac03`).

## Phase 1: Setup

- [X] T001 Add the `mg2459_disk_failure` program skeleton (case dispatch ac01/ac02/ac03/child, `<case>: OK` line) in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T002 Register the program and `backlog.r8_186.ac01..ac03` (PASS_REGULAR_EXPRESSION "mg2459_disk_failure <case>: OK", TIMEOUT 300, offscreen environment) after the MG-2458 block in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare `containsRawPath(std::string_view)` and `personFaultText(const Error&)` per contracts/fault-text.md in include/midigenesis/workspace/disk_fault.h
- [X] T004 Implement both in src/workspace/disk_fault.cpp (no regex, standard library only; "a raw message is returned unchanged when it is not empty and holds no path")

## Phase 3: User Story 1 - safe version, retry, export, lock, writer queue (P1)

**Independent test**: `backlog.r8_186.ac01`

- [X] T005 [US1] Case ac01 part 1: engine disk-full on an edit; tracker Failed; header SaveFailed with safeRevision = stored head and retryOffered; paid work paused; stored state unchanged (fresh read-only connection) in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T006 [US1] Case ac01 part 2: project lock held by the session; a second tryAcquire on the same folder reports HeldByOther and writes nothing in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T007 [US1] Case ac01 part 3: writer queue with three commit jobs and a failing first COMMIT; no overlap, submission order, head moves only to successful versions in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T008 [US1] Case ac01 part 4: limit lifted, retry Saved once (versions + 1), header Saved naming the new head; export of the stored head to another folder loads back as the edited music in tests/workspace_qt/mg2459_disk_failure.cpp

## Phase 4: User Story 2 - recovery copy notes, no raw paths (P1)

**Independent test**: `backlog.r8_186.ac02`

- [X] T009 [US2] Case ac02 part 1: failed save adding 8 notes; recovery copy in another folder; loaded notes equal the unsaved music per track (pitch, start, duration, velocity) and differ from the head in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T010 [US2] Case ac02 part 2: six fault kinds with path-carrying store messages; classifier message/action and personFaultText hold no path; the raw input does (oracle proven) in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T011 [US2] Use personFaultText for the save tooltip and the drafts text in src/shell/project_header.cpp
- [X] T012 [US2] Use personFaultText for the badge text in src/workspace/autosave.cpp
- [X] T013 [US2] Case ac02 part 3: header text/tooltip/accessibleName (save and drafts) and the autosave badge text hold no path for a path-carrying error in tests/workspace_qt/mg2459_disk_failure.cpp

## Phase 5: User Story 3 - termination mid-save stays unresolved (P2)

**Independent test**: `backlog.r8_186.ac03`

- [X] T014 [US3] Child mode: open the song, stage checkpoint with the change's draft, save through autosave with a COMMIT hook that prints READY and blocks in tests/workspace_qt/mg2459_disk_failure.cpp
- [X] T015 [US3] Case ac03: spawn the child with QProcess, wait for READY, kill; reopen: head and music equal the seed, integrity clean; scanRecovery not Clean, checkpoint draft equals the change and differs from the head; fresh tracker not Saved in tests/workspace_qt/mg2459_disk_failure.cpp

## Phase 6: Polish and verification

- [X] T016 Build `mg_qt_tests mg_core_tests` through the token and run `^backlog\.r8_186\.` plus the existing header, autosave and disk-fault tests (quickstart.md)
- [X] T017 Planted faults: (a) personFaultText returning e.message unchanged → ac02 fails; (b) header SaveFailed branch dropping safeRevision → ac01 fails; (c) child killed before the stage checkpoint is written (scan Clean) → ac03 fails; revert each and record in the commit message
- [X] T018 Governance: interface index check (MODE=check, "0 defects") and test honesty (honesty-reasons.json entry for mg2459_disk_failure if required), `^governance\.(interface_index|r6_test_honesty)$`
- [X] T019 Add `backlog.r8_186.ac01..ac03` to tests/governance/gate_core_step/core-step-dropped-tests.tsv only if the core-step check requires it (not required: Qt-only tests, as for MG-2457/MG-2458); remove RESUME.md

## Dependencies

T001-T002 → T003-T004 → US1, US2, US3 (independent of each other; all in one source file, so done in order) → T016-T019.

## Parallel examples

T003/T004 can run beside T001/T002 (different files). T011 and T012 are in different files ([P] possible).

## Implementation strategy

MVP = US1 (ac01). Then US2 (the product fix), then US3.

## Phase 7: Convergence

- [X] T020 In case ac01, lift the page limit and call retry() on the same open song before the writer-queue part; assert Saved once (versions + 1), paid work available again and the header Saved naming the new head, in tests/workspace_qt/mg2459_disk_failure.cpp, per US1/AC2 (partial)
