# Tasks: Provider alternate kept in the candidate inbox (MG-2986)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/receipt-alternate.md
**Tests**: requested by the spec (FR-007).

## Phase 1: Setup

- [X] T001 Add `ReceiptAlternate{proposed, provenance="{}"}`, `ReceiptInput::nativeFallback` (default false), `ReceiptInput::alternate` (optional) and `Receipt::alternateCandidate/alternateProposal` (optional) in include/midigenesis/workspace/request_journal.h

## Phase 2: Foundational

- [X] T002 Factor the main result's checks (valid complete version; "the base's locks unchanged"; no locked-material change; heard-as-before) into one helper used for both the main result and the alternate in src/workspace/request_journal.cpp

## Phase 3: User Story 1 - Both answers wait in the inbox (P1)

**Independent test**: one landing with an alternate gives 2 pending proposals of the same attempt, each opening to its version and naming the other.

- [X] T003 [US1] In recordReceipt, with an alternate: allocate a second candidate and proposal id, write the alternate's blobs, candidate and pending proposal in the same transaction (same task and attempt) in src/workspace/request_journal.cpp
- [X] T004 [US1] Write provenance links: main `source: "native_fallback"` (when nativeFallback) and `alternate: <cnd id>`; alternate `source: "provider"`, `alternate_of: <cnd id>`; each provenance "<= 4000 bytes after the journal's keys are added" in src/workspace/request_journal.cpp
- [X] T005 [US1] Add `alternate_candidate` and `alternate_proposal` to the `candidate.received` event payload only when an alternate is stored; return the ids in Receipt in src/workspace/request_journal.cpp
- [X] T006 [US1] Test: pair stored, both open via proposal(id), links name each other, approving the main leaves the alternate pending and opening unchanged, in tests/core_standalone/mg2986_provider_alternate.cpp

## Phase 4: User Story 2 - The alternate is checked like any result (P2)

**Independent test**: a lock-changing alternate stores nothing and the attempt can still land.

- [X] T007 [US2] Refuse with `ws.journal.invalid`: alternate without nativeFallback; caller-written `source`/`alternate`/`alternate_of`; an alternate failing any T002 check; nothing stored, in src/workspace/request_journal.cpp
- [X] T008 [US2] Test the refusals (lock change, base-lock change, missing flag, caller link key) store 0 candidates and that the attempt then accepts a plain landing stored exactly as before (no new provenance keys, no new event keys), in tests/core_standalone/mg2986_provider_alternate.cpp

## Phase 5: Polish

- [X] T009 Register `backlog.mg2986.ac01_provider_alternate_kept` in tests/workspace/CMakeLists.txt and add its row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T010 Build, run `^backlog\.mg2986\.|^core\.workspace_` and a planted fault (the alternate is not stored); record the split (role route wiring in the roles area; studio side-by-side view in slot 8)

## Dependencies

T001 -> T002 -> US1 (T003-T006) -> US2 (T007-T008) -> T009-T010. Single file for the core, so no [P] tasks.

## Implementation Strategy

MVP is US1 (the pair kept); US2 hardens the refusals in the same file.

## Implementation notes (2026-12-22)

- T010: `^backlog\.mg2986\.` and `^core\.workspace_receipt` pass. Planted fault (the alternate is not stored:
  `if (in.alternate)` -> `if (false)` in recordReceipt) fails ac01 at `avail->size() == 2`; restored and rebuilt.
- Analysis C1 (identical alternate kept) and U1 (attempt still dispatched after a refusal) are covered in the test.
- Split (follow-up ids): the role route that falls back to the native generator passes `nativeFallback` and the provider
  answer (roles area); the studio inbox shows the pair side by side (slot 8).
