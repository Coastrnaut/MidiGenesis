# Tasks: MG-576 Privacy and security guide

**Input**: specs/576-mg-576-privacy-and-security-guide/ (plan, spec, research, data-model, contracts, quickstart)

Tests requested (FR-006, FR-010, constitution V): checker rules and register discovery come before the guide text.

## Phase 1: Setup

- [X] T001 Record source revision in .autonomy/evidence/MG-576/source-revision.txt
- [X] T002 Add CTest `docs.guide_privacy_security` to tests/round3_guides.cmake

## Phase 2: Foundational (test-first)

- [X] T003 Extend `registered_tests` in scripts/threat_check.py: also scan tests/*.cmake for `add_test(NAME`, collect `mg_add_qtest(<name>` names, map stems of tests/workspace_qt/test_*.cpp for `stem::function`
- [X] T004 Add `privacy-security` entry to scripts/guide_facts_check.py: sections from data-model.md, "Minimum 30 source facts", required codes `privacy.raw_media`, `payload.mismatch`, `response.injection`, `response.unexpected_tool`, `consent.revoked`, `net.offline`; rules `threat` and `retention` per contracts/privacy-guide-rules.md; four self-test mutations
- [X] T005 Red phase: run the guide checker before the guide exists (exit 2) into .autonomy/evidence/MG-576/red-phase.log

## Phase 3: User Story 5 - Threat model aligned (P2, but blocking the guide's threat table)

- [X] T006 [US5] Append T26..T32 to docs/security/threat-register.json (categories/areas from research.md decision 3), each mitigation `implemented` with existing tests resolvable by threat_check
- [X] T007 [US5] Regenerate docs/security/threat-model.md with `python -I scripts/threat_check.py --write`; run `python -I tests/scripts/test_threat_check.py`

## Phase 4: User Story 1 - Data flow (P1) MVP

- [X] T008 [US1] Write `## Provider data flow` and `## What is sent and what is not` in docs/guides/privacy-security.md with source facts

## Phase 5: User Story 2 - Transcripts and retention (P1)

- [X] T009 [US2] Write `## Transcripts and retention` (both mechanisms, what deletion cannot reach) in docs/guides/privacy-security.md with source facts

## Phase 6: User Story 3 - Archives (P1)

- [X] T010 [US3] Write `## Archives, backups and exports` in docs/guides/privacy-security.md with source facts

## Phase 7: User Story 4 - Credentials (P2)

- [X] T011 [US4] Write `## Credentials` and `## Audit records` in docs/guides/privacy-security.md with source facts

## Phase 8: Threat table and polish

- [X] T012 [US5] Write `## Threat model alignment` (rows for T26..T32 and T09, T10, T11, T25; open threats T01, T20 named as open), `## Limitations`, `## Related documents` in docs/guides/privacy-security.md
- [X] T013 Add a Round 3 section with a link to the guide in docs/security.md
- [X] T014 Green runs (guide checker, self-test, threat_check, test_threat_check, provider_privacy_check, scope_check) into .autonomy/evidence/MG-576/
- [ ] T015 Configure and run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` into .autonomy/evidence/MG-576/ctest-governance-docs.log
- [ ] T016 `git merge main`; rerun T014/T015 if main changed; commit scoped

## Optional real validation

None: no provider request; a real second-Windows-account transcript check stays owner-only (MG-491 limitation).

## Dependencies

T003-T004 before T006-T012; T006 before T012 (threat rows need register IDs). All guide tasks edit one file:
sequential. T003 and T004 can be done in parallel (different files).
