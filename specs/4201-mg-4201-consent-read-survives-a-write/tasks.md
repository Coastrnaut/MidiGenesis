# Tasks: A consent read survives another program's write (MG-4201)

**Input**: specs/4201-mg-4201-consent-read-survives-a-write/ (spec.md, plan.md, research.md, data-model.md, quickstart.md)
**Tests**: required. The spec's acceptance criteria name the checks and a planted fault.

## Phase 1: Setup

- [X] T001 Register the new test program `mg4201_consent_read_check` in tests/privacy_provider.cmake (mg_core_tests launcher, linked to mg_core only), with the CTest entries `backlog.mg4201.ac02_held_open_read`, `backlog.mg4201.ac03_unreadable_refused` and `backlog.mg4201.ac04_no_consent_lost`. Each has PASS_REGULAR_EXPRESSION "mg4201_consent_read_check: OK <case>" and TIMEOUT 300 (done: the three CTest entries backlog.mg4201.ac02_held_open_read, ac03_unreadable_refused and ac04_no_consent_lost ran and passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Phase 2: User Story 1 - Several songs record consent at once (P1)

**Goal**: a read that meets another program's replace tries again and succeeds. **Independent test**: ac02, then the many-writers proof.

- [X] T002 [US1] Write the case `held` in tests/core_standalone/mg4201_consent_read_check.cpp. On Windows a thread holds the store open with share mode 0 for 300 ms, and the test calls findProvider (a read outside the lock) and recordProvider (a read inside a write) with lockWait 2000 ms. Both reach load(), both must succeed, and the grant must be found afterwards. (recordSongConsent's early read is the same load(); the many-writers run covers it.) On other platforms the case prints "skip (no unopenable moment on this platform)" and OK (done: backlog.mg4201.ac02_held_open_read passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T003 [US1] In src/workspace/consent_store.cpp, ConsentStoreFile::load(): once `fs::exists` says yes, try the open again every `options_.lockStep` until it opens or `options_.lockWait` has passed. After the wait, keep today's `ws.consent.store_io` "the consent store cannot be opened" (FR-001, FR-002) (done: the retry of load() is what backlog.mg4201.ac02_held_open_read needs, and it passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Phase 3: User Story 2 - A store that stays unreadable is still refused (P1)

**Goal**: a refusal stays a refusal. **Independent test**: ac03.

- [X] T004 [US2] Write the case `unreadable` in tests/core_standalone/mg4201_consent_read_check.cpp, with three store states. None of them may count as consent: (done: backlog.mg4201.ac03_unreadable_refused passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
  - Held longer than lockWait (lockWait 200 ms, Windows only, otherwise skip): load(), findProvider and recordProvider each end with ws.consent.store_io "the consent store cannot be opened", after at least lockWait, and nothing is written.
  - Damaged: ws.consent.store_damaged, in less than lockWait.
  - Missing: no consent, in less than lockWait.

## Phase 4: User Story 3 - No recorded consent is ever lost (P2)

**Goal**: writes from several threads at once lose nothing. **Independent test**: ac04.

- [X] T005 [US3] Write the case `no_loss` in tests/core_standalone/mg4201_consent_read_check.cpp: 4 threads each record 25 provider grants (distinct destinations) in one store at once, and afterwards providerGrants() holds all 100 (done: backlog.mg4201.ac04_no_consent_lost passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)

## Phase 5: Polish & proof

- [X] T006 If governance.r6_test_honesty asks for them, add test-honesty entries for the new tests, each with a true reason, in the reasons file it reads under tests/ (done: governance.r6_test_honesty passed in the combined build of 04e0c32c4d, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log)
- [X] T007 Planted fault: build load() with a single attempt. `backlog.mg4201.ac02_held_open_read` must fail; record its failure line in plan.md. Then restore the retry (2026-12-24, group 2: ac02 and ac03 failed, ac01 and ac04 passed; lines in plan.md "## Results"; log spec-handover/MG-4201-plants-run-2026-12-24/planted-4201-single-attempt.ctest.log)
- [X] T008 Run `^backlog\.mg4201\.|^backlog\.r8_257\.|consent` through the test token. Then rerun the many-writers proof (C:/GIT/MidiGenesis-tmp/mg4201-proof/run.sh) against the new build. Record both results under "## Results" in plan.md, with the counts before and after (AC-1, SC-001) (done: plan.md "## Results": the regex at 04e0c32c4d, 14 of 14 passed, C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log; the proof at fd41692173, 96 of 96 rc=0 against 93 and 3 before, batch-p-logs/mg4201-proof-A/result-fd41692173.txt)
- [X] T009 (2026-12-24, group 2: backlog.mg4201.ac01_programs_share_one_store passed, C:/GIT/MidiGenesis-tmp/group-logs/g2/test-1.log and test-3.log; planted-4201-g2-no-lock.patch (writers take no lock) turned it and ac04 red, spec-handover/MG-4201-plants-run-2026-12-24/; the single-attempt plant of T007 leaves it green) [US1] [US3] Test (small-tests list, group A, lead 2026-12-23): 8 programs at once, 12 rounds, all on ONE shared consent store path (a mode of `r6_consent_single_store concurrent` that does not empty the folder): no program is refused with `ws.consent.store_io`, and every consent each program recorded is in the store at the end (SC-001, SC-004). T008's 96 runs used a store of their own each (reader EE, rechecks/read-ee-gate1.md item 6)

## Dependencies

- T001 comes first.
- T002, T004 and T005 are independent cases, but they share one file, so write them in turn.
- T003 comes after T002, so the test is seen to fail first.
- T007 and T008 come last; T009 after T008.

## Implementation strategy

US1 (T002 and T003) is the fix. US2 and US3 guard it. Everything is on one branch, with one commit per step.

Note (2026-12-23, group 2): T007's plant is C:/GIT/MidiGenesis-tmp/spec-handover/planted-4201-single-attempt.patch (load()
opens once); its failure line goes into plan.md after the joint build. T009: the `many` mode of
tests/cli/studio/consent/consent_single_store.cpp already runs 8 programs on ONE store path and checks that none is refused
and every recorded consent is in the store; its registration backlog.mg4201.ac01_programs_share_one_store now runs 12 rounds
(TIMEOUT 900). Both boxes stay open until the run. MG-4365 (a withdrawal overwritten by an older write) is not this feature.

## Phase 6: Convergence

- [x] T010 Run the 12 rounds of 8 programs also with the wait the studio uses, the default ConsentStoreOptions of 5000 ms (backlog.mg4201.ac01_programs_share_one_store_studio_wait), red with planted-4201-short-wait.patch per SC-001 (partial) (ticked 2026-12-26 from the logs: green, "Test #3573: backlog.mg4201.ac01_programs_share_one_store_studio_wait ... Passed 56.57 sec", gate 8, MG-1807 run 20261226T203601Z at c2fe184ad3, test-product.log; red with planted-4201-short-wait.patch, integration check join-r2/g8b at c2fe184ad3, 2026-12-26, p32-4201-wait.log: "Test #3573: backlog.mg4201.ac01_programs_share_one_store_studio_wait ...***Failed  Required regular expression not found. Regex=[r6_consent_single_store: OK many"; green again after the plants: p32-clean "100% tests passed out of 6") (opened again 2026-12-26: the studio-wait check changed at 2a518bf38e and SC-001 was clarified the same day, so the earlier logs no longer fit the test; it needs a new green run and a new red run with planted-4201-short-wait.patch at 2a518bf38e or later, made by the lead after the candidate's build) (ticked 2027-01-01: closeout/reads-code1.md, red closeout/plant-MG-4201-short-wait.log at 1fcc4d9e9d, green gate 42)
