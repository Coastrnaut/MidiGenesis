# Tasks: MG-495 Provider privacy review

**Input**: spec.md, plan.md, data-model.md, contracts/provider-privacy-check.md, research.md
**Tests**: required (test-first; red log before implementation). No src/ change (divergence).

## Phase 1: Setup

- [X] T001 Add sources S414..S419 (Anthropic API retention page, commercial retention article, Commercial Terms, LM Studio offline, serve-on-network, server settings) with Round 3 fields to docs/research/sources.json and docs/research/source-register.md; run python -I scripts/research_check.py

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/scripts/test_provider_privacy_check.py planting >= 10 defect kinds: missing notice section, missing labelled line in a provider section, provider section without "unknown", Claude section missing S414/S415/S416, local section missing S417..S419, offline section without "no provider", missing check date, unattributed blanket phrase in notice, blanket phrase with source ID but no attribution, blanket phrase in review outside `## Forbidden claims`, follow-up row without owner MG-ID, unknown source ID, missing review marker, e-mail or user-profile path or key-shaped text in notice
- [X] T003 Register CTest governance.provider_privacy and governance.provider_privacy_negative in tests/CMakeLists.txt
- [X] T004 Run the self-test before the checker exists; save .autonomy/evidence/MG-495/red.log

## Phase 3: US2 Checker (P1)

- [X] T005 [US2] Implement scripts/provider_privacy_check.py per contracts/provider-privacy-check.md and data-model.md (blanket phrase allowed only with "source ID AND attribution (`states`, `says`, `calls`, `according to` or a double quote)" or inside `## Forbidden claims`)

## Phase 4: US1 Notice (P1)

- [X] T006 [US1] Write docs/guides/provider-privacy-notice.md with the six sections; Claude section states the API key travels to Anthropic in a request header (never in the body, never to other hosts); local and remote-server sections disclose forwarding possibilities and unknown retention

## Phase 5: US3 Review and follow-ups (P2)

- [X] T007 [US3] Write docs/round3/research/provider-privacy-review.md: scope, divergence, sources, method, data-recipient table (4 rows), findings, follow-ups F1.. (owner MG-ID, "not changed in MG-495"), forbidden claims, limitations, evidence status marker
- [X] T008 [US3] Audit docs/guides/provider-operations.md and docs/guides/api-mcp-setup.md for blanket wording (read-only) and record hits as follow-ups in the review

## Phase 6: Polish

- [X] T009 Record in docs/round3/research/provider-privacy-review.md a follow-up to link the notice from docs/guides/provider-operations.md (shared guide left untouched because provider work is concurrent)
- [X] T010 Run checker, self-test, research_check, `ctest -R "^(governance|docs)\."`; save green logs in .autonomy/evidence/MG-495/

## Dependencies

T001 -> T002..T004 -> T005 -> T006, T007, T008 -> T009 -> T010. MVP: T001..T006.
Optional real validation (separate): owner reading the notice during walkthrough W6 (MG-315).
