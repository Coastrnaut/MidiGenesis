# Tasks: A consent update keeps what this version doesn't know

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: Setup

- [ ] T001 Register backlog.mg4794.keeps_unknown in tests/privacy_provider.cmake

## Phase 2: User Story 1, nothing is lost (P1)

- [ ] T002 [US1] Test with unknown entries and with the members place, file, after and rights_answers in tests/core_standalone/mg4794_consent_unknown_check.cpp
- [ ] T003 [US1] Keep them in include/midigenesis/workspace/consent_store.h and src/workspace/consent_store.cpp

## Phase 3: User Story 2, a new decision replaces (P1)

- [ ] T004 [US2] Test of a new consent, a new and a cleared answer, one consent and all consents taken back in tests/core_standalone/mg4794_consent_unknown_check.cpp
- [ ] T005 [US2] Remove the unreadable entry for the same thing in src/workspace/consent_store.cpp

## Phase 4: Finish

- [ ] T006 Green log of the new test and of the other consent tests (bytes as before: backlog.mg4365)
- [ ] T007 Fault patches closeout/plants-small/4794-*.patch, run after the owner's yes

## Dependencies

T001, T002, T004 before T003, T005; then T006, T007.
