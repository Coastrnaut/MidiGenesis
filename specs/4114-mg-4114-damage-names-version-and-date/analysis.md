# Specification Analysis Report: MG-4114

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Inconsistency | MEDIUM | spec.md Edge Cases; tasks.md T003, T005 | "one pass over the history per report" but T005 calls the per-hash lookup once per problem line (n passes for n damaged objects) | T003 builds the version list once (an index) and looks hashes up in it; T005 builds it once per report |
| U1 | Underspecification | MEDIUM | spec.md Edge Cases (version record); tasks.md T011 | the part "the whole version record" has no assertion | T011 also damages an envelope and expects "its whole version record" |
| U2 | Underspecification | LOW | spec.md Edge Cases (cannot list) | the fixed words for an unlistable history have no task | T011 asserts `damageWords` of a context with listed = false |
| I1 | Inconsistency | LOW | tasks.md T004 | `Ctx.dir` is the first argument also for commands whose first argument is not a song (restore BACKUP) | T004: when the read-only open fails, the message stays unchanged (stated) |

## Coverage

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 command line | yes | T004, T005, T008 | refusals and validate/health lines |
| FR-001 studio window | yes | T007, T010 | song open |
| FR-001 MCP | yes | T006, T009 | the song tools of `midigenesis_ws_mcp --workspace DIR` (research R6) |
| FR-002 newest and count | yes | T003, T011 | |
| FR-003 codes, exits, text kept | yes | T004, T006, T008 (AC-3) | |
| FR-004 no content | yes | T003 (fixed words only), T011 | |
| FR-005 read only | yes | T003, T011 (nothing written) | |
| SC-001 | yes | T008, T009, T010 | |
| SC-002 | yes | T011 | the count is shown in one place's words, shared by all three (same function) |
| SC-003 | yes | T008 | |
| SC-004 | yes | T013 | planted "hash only" |
| AC-1 (ledger) | yes | T008, T009, T010 | |
| AC-2 (ledger) | yes | T011 | |
| AC-3 (ledger) | yes | T008 | |

Constitution: no conflict (helper in mg_core uses no Qt; nothing stored; no network).
Unmapped tasks: none (T001, T012 are setup and docs).

Metrics: 5 FR + 4 SC + 3 AC; 13 tasks; coverage 100%; ambiguities 0; duplications 0; critical 0.

Next: apply C1, U1, U2, I1 in tasks.md, then implement.

## Applied (autonomous run, reversible)

C1, U1, U2 and I1 applied to tasks.md in the commit after this report.
