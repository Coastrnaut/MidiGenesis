# Tasks: The connect test reads its practice key back first

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: the check was written directly into the existing test (commit 2cc25fe7ef). It was not run red first. The test passed afterwards in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. This list was revised after the code.

No setup and no foundation is needed: the test and its registration exist.

## Phase 1: User Story 1, a store fault is named as one (P1)

**Goal**: the failure names the store. **Independent test**: test_real_validation_connect, slot preflightProbeStopsBeforeDispatch.

- [ ] T001 [US1] Read the practice key back right after storing it and before the first preflight, in tests/qt/test_real_validation_connect.cpp (FR-001, FR-004)
- [ ] T002 [US1] One sentence for "nothing came back" and one for "another text", both name the store, none shows a key or the returned text, in tests/qt/test_real_validation_connect.cpp (FR-002, FR-003)
- [ ] T003 [US1] A reader compares the slot before and after commit 2cc25fe7ef: no check removed, no program code changed (FR-005)

## Phase 2: Finish

- [ ] T004 Green log of the good case: own-1.log, test_real_validation_connect
- [ ] T005 Planted fault, only after the owner's yes, not run: closeout/plants-small/5221-store-gives-nothing.patch must end preflightProbeStopsBeforeDispatch with "did not give back the mock key" (scenario 2, SC-001)
- [ ] T006 Write a second planted fault in which the store gives back another text, and run it with T005; it must end the same slot with "gave back another text". Written, not run: closeout/plants-small/5221-store-gives-another-text.patch (scenario 3, found by the analyze step)
- [ ] T007 connectRefusesAnotherRingsKey in tests/qt/test_real_validation_connect.cpp, which also stores a practice key, gets the same check (ruling 660). Built; no green log yet. The test uses the practice store in memory (practiceCredentialStore()), not this computer's key store

## Dependencies

T001, T002, T003, then T004 to T007 in any order. Nothing runs in parallel, it is one file.

## Checked against the code (implement step, 2027-01-01, tip e2eacca736; no code changed, no box ticked)

- T001: present at tests/qt/test_real_validation_connect.cpp:837-841, after the store took the key (836) and before the first run (845).
- T002: present, two fixed sentences; neither prints the key or the returned text.
- T003: commit 2cc25fe7ef adds 5 lines to this test and removes none; no program file is in it. A reader decides on the box.
- T004: the log names the test as passed. T005 not run, T006 not written, T007 not decided (both done later, see above).
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.
