# Tasks: MG-427 Proposal overlay

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/proposal-contract.md](contracts/proposal-contract.md)
**Tests**: required (constitution V).

## Phase 1: Setup

- [X] T001 Register sources S662, S663 in docs/research/sources.json and docs/research/source-register.md; docs/round3/research/proposal-overlay.md

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/core_standalone/pianoroll_proposal_check.cpp: brute-force oracle over >= 500 random pairs (FR-001, SC-001), order (FR-009), locks (FR-008), invalid inputs (FR-006), fingerprint mutations/identical rebuild (FR-005, SC-003), overlay layers/styles/culling/hidden (FR-002, FR-007), drawnNotes/hitTest unaffected (FR-003, SC-005), text fixture (FR-004, SC-004), 100k timing (NFR-002)
- [X] T003 [P] Write tests/fixtures/pianoroll/proposal_text.txt (expected lines and summary for the fixed fixture)
- [X] T004 Register core.pianoroll_proposal in tests/pianoroll.cmake; header + stub; red-phase log .autonomy/evidence/MG-427/red-phase.log

## Phase 3: User Story 1 - see a proposal in place (P1)

- [X] T005 [US1] Implement diffProposal and sceneFingerprint in src/pianoroll/proposal.cpp
- [X] T006 [US1] Implement appendProposalOverlay (styles per kind, track colours, badges, culling, hidden layers) in src/pianoroll/proposal.cpp

## Phase 4: User Story 2 - read the change as text (P1)

- [X] T007 [US2] Implement proposalSummary and proposalLines (bar/beat, pitch label, length, velocity, lock suffix, cap) in src/pianoroll/proposal.cpp

## Phase 5: User Story 3 - stale previews disappear (P1)

- [X] T008 [US3] Widget preview API and stale rule in src/gui/pianoroll_raster.h/.cpp (setScene fingerprint compare, notice, accessible text)

## Phase 6: User Story 4 - preview never edits (P2)

- [X] T009 [US4] tests/gui/test_layered_roll_proposal.cpp: show/scroll/zoom/clear x100 with byte-identical song, overlay centres hit only current notes, stale clear + notice, identical scene keeps, accessible summary

## Phase 7: Polish

- [X] T010 Release build -j 16, targeted ctest incl. regression suites, core build + ctest; .autonomy/evidence/MG-427/verification.log with the measured diff time and host

## Dependencies

T002-T004 before T005-T009; T005 before T006/T007; T008 after T005-T007. MVP: US1 + US2 (core). Parallel: T003 with T002.

## Real-validation (optional, owner)

Visual judgement of the cue legibility on the owner's display is not part of this gate (MG-431 native smoke covers a capture).
