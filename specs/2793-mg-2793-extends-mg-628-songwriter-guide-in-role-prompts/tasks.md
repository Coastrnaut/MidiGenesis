# Tasks: An AI that writes melodies is told the strong-beat rule

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [quickstart.md](quickstart.md)

Nothing is left to build: no setup and no foundation tasks. The code came with MG-625 and MG-628. The boxes stay open until
an independent reader confirms them in a written report.

## Phase 1: User Story 1 - The rule reaches the AI (P1)

**Goal**: each request that asks an AI for a melody states the rule.

**Independent test**: the two tests of [quickstart.md](quickstart.md).

- [ ] T001 [US1] Reading: the hook text states the rule for strong and weak beats (FR-001), `kMelodySystemV2` in `src/orchestration/prompt_kit.cpp`, sent by `providerHooks()` in `src/orchestration/specialists/melody_specialist.cpp`
- [ ] T002 [US1] Reading: the default plan text states the rule for themes (FR-002), rule 6 of `kPlanSystemV2` in `src/orchestration/prompt_kit.cpp`
- [ ] T003 [US1] Reading: the melody part's rules state it for strong and weak beats (FR-003), `kRoleMelody` in `src/orchestration/prompt_kit.cpp`
- [ ] T004 [US1] Test: `core.prompt_kit` compares the hook request with its text and holds each text to a fixed hash (FR-001, SC-001, SC-002), in `tests/core_standalone/prompt_kit_check.cpp`; Passed in gate 42
- [ ] T005 [US1] Test: `core.songwriter_guide` compares the plan request with its text and finds the part's rules in each comment request (FR-002, FR-003, SC-001, SC-002), in `tests/core_standalone/songwriter_guide_check.cpp`; Passed in gate 42

## Dependencies

None; the five can be read in any order. Log: `.autonomy/evidence/MG-1807/20270101T234137Z/test-product.log`.
