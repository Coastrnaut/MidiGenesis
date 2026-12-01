# Tasks: MG-471 Provenance badges

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/provenance-badges.md
**Tests**: required (test-first); red log in `.autonomy/evidence/MG-471/red-phase.log` before implementation.

## Phase 1: Setup

- [X] T001 [P] Research notes and source S845 (reused S842, S624) in `docs/round3/research/mg-471-provenance-badges.md`, `docs/research/sources.json`, `docs/research/source-register.md`, `docs/round3/research/research-review.md`
- [X] T002 Register `core.agentviz_provenance_badges` in `tests/agentviz.cmake`

## Phase 2: Foundational

- [X] T003 Header `include/midigenesis/orchestration/provenance_badges.h` per contract with a stub `src/orchestration/provenance_badges.cpp`; additive `ProposalDetail::auditRecords` declaration in `include/midigenesis/orchestration/proposal_detail.h` (left empty by the stub phase)

## Phase 3: User Story 1 - who made this music (P1)

- [X] T004 [US1] Core check `tests/core_standalone/agentviz_provenance_badges_check.cpp` on the memory store: offline candidate -> algorithmic; candidate linked to a Claude audit row with "claude-sonnet-4-5-20250929" -> Claude, model "claude-sonnet-4-5", version "20250929"; local-compatible row "qwen/qwen3.8-27b" -> Qwen; local-compatible "other-model" -> local model; provider candidate with no row -> unknown provider (profile named); version authors user/system/agent:<role>; `splitModelVersion` table; detail.auditRecords equals the rows linked to the result; zero writes (FR-001..FR-003, FR-005, FR-008, SC-001, SC-003)
- [X] T005 [US1] Implement `src/orchestration/provenance_badges.cpp`; fill `auditRecords` in `src/orchestration/proposal_detail.cpp` from the rows it already collects; add the nine author-kind cues to `src/orchestration/agent_viz.cpp`

## Phase 4: User Story 2 - mocks and replays never models (P1)

- [X] T006 [US2] Extend the check: mock candidate with a model label, mock audit row with kind "claude", replay row ("replay:...") with a model label, and mixed real + mock rows -> mock/replay kinds, `realModel()` false and no model label in the text (FR-004, SC-002)
- [X] T007 [US2] Show the badge on task cards: `TaskLastResult::badge` filled by `roleTaskCardsFor` via `candidateBadge` in `src/orchestration/role_task_cards.cpp`; extend `tests/core_standalone/agentviz_task_cards_check.cpp` (mock card's last result says "mock - scripted test result, not a real model") (FR-007)

## Phase 5: Badge widget

- [X] T008 GUI test `tests/gui/test_provenance_badge_label.cpp` (each kind: text, colour token of the kind in the light theme, accessible name = text) and implement `src/gui/provenance_badge_label.{h,cpp}` (FR-006)

## Phase 6: Polish and verification

- [X] T009 Release build, targeted ctest (`agentviz|provenance|proposal_detail|task_cards|task_event_strip`), core-only Release build and test, governance and docs suites; logs in `.autonomy/evidence/MG-471/`
- [X] T010 [P] `python -I scripts/research_check.py`

Optional real validation: none (no provider is called; a real Claude/Qwen exchange badge is exercised through stored audit rows only).

## Dependencies

T002, T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. T001, T010 independent. MVP: US1 + US2.
