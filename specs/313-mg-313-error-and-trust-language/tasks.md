# Tasks: MG-313 Error and trust language

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/trust-check.md
**Tests**: required.

## Phase 1: Setup

- [X] T001 Confirm S380, S385, S386, S396, S397, S398 inform MG-313 in docs/research/sources.json; run `python -I scripts/research_check.py`

## Phase 2: Foundational

- [X] T002 Write negative self-test tests/scripts/test_ux_trust_check.py (missing part, empty actions, more than 3 actions, action without verb, "Saved" with save=pending, "completed" with task=uncertain, listening claim, money without reported usage, money without "estimate", "free" with remote network, provider deletion promise, local privacy promise, blame phrase, automatic resend promise, glossary avoided word, missing required message, missing label, key-shaped text, e-mail address, user-profile path, stale rendered section, negated "not saved" accepted)
- [X] T003 Implement scripts/ux_trust_check.py (check, render) per contracts/trust-check.md
- [X] T004 Record red-phase log .autonomy/evidence/MG-313/red-phase.log

## Phase 3: User Story 1 - Messages with four parts (P1)

- [X] T005 [US1] Write docs/round3/ux/messages.json messages (≥ 16 from FR-002 plus FR-009, FR-010), each with state, title, happened, safe, notSaved, 1-3 verb actions, severity, sources

## Phase 4: User Story 2 - No false claims (P1)

- [X] T006 [US2] Review every message against the claim rules; render docs/round3/ux/trust-language.md generated section; run both the trust and glossary checkers to 0 defects

## Phase 5: User Story 3 - Uncertainty labels (P2)

- [X] T007 [US3] Write the labels table in messages.json (save, network, task, cost) with meaning, actions and forbidden claims; rules section in trust-language.md

## Phase 6: Polish

- [X] T008 [P] Research notes docs/round3/research/error-and-trust-language.md
- [X] T009 Register `ux.trust_language` and `ux.trust_language_negative` in tests/round3_ux.cmake
- [X] T010 (Release ctest only; native build skipped per lead speed rule 2026-11-30 for design/doc features) Native verification (ctest Release and core-only) with logs in .autonomy/evidence/MG-313/
- [X] T011 Scoped commit for MG-313

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T009 → T010 → T011; T008 parallel.

## Phase 7: Convergence

- [X] T012 Refuse, in scripts/ux_trust_check.py, offline-state messages that describe a provider as contacted (answered, responded, was sent to, reached) unless negated, with a negative case in tests/scripts/test_ux_trust_check.py per Edge Cases: offline mode (partial)
