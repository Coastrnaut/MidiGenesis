# Specification Analysis Report: MG-1321

Artifacts: spec.md, plan.md, research.md, data-model.md, contracts/cell-retry.md, tasks.md; constitution 3.1.0.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| I1 | Inconsistency | HIGH | spec.md Edge Cases, FR-006, FR-005; data-model.md | A cancellation was listed as an uncertain outcome in FR-006 but has its own `cancelled` outcome, and the edge case said only "ends the cell", so whether a cancelled cell may be replayed was undefined (the key ring keeps a cancelled send reserved, as uncertain) | `cancelled` now blocks a replay like `uncertain` until a person resolves it (spec, data model, T004, T006, T012) |
| C1 | Coverage | MEDIUM | spec.md SC-004; tasks.md | SC-004 (bound never exceeded over 100 planted runs) had no task, and the run mix was not defined | SC-004 defines the seeded mix; T007 adds the 100-run sub-case |
| I2 | Inconsistency | LOW | spec.md Clarifications Q2; research.md R7 | The clarification said MCP or role calls are "refused", while research found no MCP keys tool exists | Clarification reworded: no MCP or role tool exposes the actions; session calls by other actors are refused |
| U1 | Underspecification | LOW | data-model.md Decision; contracts/cell-retry.md Codes | `keyring.all_keys_exhausted`, `keyring.unknown_label` and `keyring.log_full` were used but not listed in the contract | Listed as reused existing codes |
| U2 | Underspecification | LOW | tasks.md T012 | Whether a rate-limited attempt blocks a later send was not stated | T012 states it does not (outcome `refused`) |

## Coverage summary

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T005, T007 |
| FR-002 | T005, T006, T009 |
| FR-003 | T005, T006, T007 |
| FR-004 | T005, T007 |
| FR-005 | T002, T003, T006, T007 |
| FR-006 | T004, T006, T012 |
| FR-007 | T012 |
| FR-008 | T004, T009, T010, T011 |
| FR-009 | T003, T007, T014 |
| FR-010 | T003, T010, T011, T014 (governance.r6_multikey_redaction) |
| FR-011 | T004, T006, T007 |
| SC-001..SC-005 | T007, T009, T012, T007, T014 |

Constitution alignment: no conflict (Qt-free core, offline tests with mocks, no automatic resend of uncertain requests,
no silent switch, person-only authorization, privacy limits).

Unmapped tasks: none (T001, T013-T015 are setup and polish).

Metrics: 11 functional requirements, 5 success criteria, 15 tasks, coverage 100%, ambiguities 0 after fixes,
duplications 0, critical issues 0.

Next action: ready for `/speckit-implement` by a build agent (not run here).
