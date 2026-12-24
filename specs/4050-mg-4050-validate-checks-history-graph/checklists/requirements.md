# Specification Quality Checklist: validate, health and the write guard report damage in the history graph

**Purpose**: Validate specification completeness and quality before proceeding to planning
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Each item was judged on its own; the note names the section that meets it.


## Content Quality

- [x] No implementation details (languages, frameworks, APIs) (met: Met: only product-facing commands, codes and exits are named; the Background's function names cite the fault; no design.)
- [x] Focused on user value and business needs (met: Met: Background and stories say why (damage passes all three today).)
- [x] Written for non-technical stakeholders (met: Met: plain words (validate, health, saving, export, backup).)
- [x] All mandatory sections completed (met: Met: background, stories, edge cases, FR, entities, SC, assumptions filled.)

## Requirement Completeness

- [x] No [NEEDS CLARIFICATION] markers remain (met: Met: no marker.)
- [x] Requirements are testable and unambiguous (reader W 2026-12-23: FR-004 said "the first history problem", the code names the first problem of any kind; now "the first problem"; for the reader) -> right on second look, reader GG item 27 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: FR-004 "the first problem" (reopened: reader II at 90b2e863e0 (C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md) judged FR-003 wrong on "backups", against reader GG; checked by the record builder: src/workspace/backup.cpp:143 calls integrityProblems (sqlite_store.cpp:2362: integrity_check, foreign keys, blob hashes, record shape), not the history check; II's text taken; open for a second look) -> reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right on second look at cf0460ec29 (bfb0258869) -> reopened: wrong (small) on reader GG round 2 at 96d06b42c9, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs-2.md; the lead took GG's sentence, checked at the named place; open for a second look (`import` runs neither check, ws_cli.cpp:1253-1260: US2 and the contract now say `reimport`; README guarded-write line in GG's words) -> wrong, reader RR (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-rr-verdicts.tsv): the Background listed `import` among the guarded commands; import writes only into a new or empty folder and runs neither check (ws_cli.cpp:1256-1259); "import, " deleted; open for a second look -> second look right, reader VV (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-vv-verdicts.tsv): "import" gone; the list equals the guard calls in ws_cli.cpp (1452, 1501, 1589, 1946, 2449, 2582, 2699); nothing weakened
- [x] Success criteria are measurable (met: Met: SC-001..004 are counts and a byte comparison.)
- [x] Success criteria are technology-agnostic (no implementation details) (met: Met: SC speak of reports, refusals and files, not internals.)
- [x] All acceptance scenarios are defined (met: Met: US1 has 3 and US2 has 3 Given/When/Then scenarios.)
- [x] Edge cases are identified (met: Met: five edge cases (remarks, unreadable history, several, held song, long history); the unreadable history is tested for health by fr002_health_history_unreadable.)
- [x] Scope is clearly bounded (reader W 2026-12-23: the MCP writer was not named; Assumptions now name MG-4384; for the reader) -> right on second look, reader GG item 27 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: the MCP bullet is true of mcp_main.cpp:151-166
- [x] Dependencies and assumptions identified (met: Met: Assumptions and FR-005 name the survey dependency.)

## Feature Readiness

- [x] All functional requirements have clear acceptance criteria (met: Met: FR-001/002 map to US1, FR-003/004 to US2.1, FR-005 to US2.3, FR-006 to US2.2, FR-007 to US1.3, FR-008 to SC-003.)
- [x] User scenarios cover primary flows (met: Met: the three places the ledger names (validate, health, guard).)
- [x] Feature meets measurable outcomes defined in Success Criteria (met: Met: SC-001..004 follow from FR-001..008.)
- [x] No implementation details leak into specification (met: Met: no internals in requirements.)

## Notes

- Product-facing names (commands, test names, diagnostic codes) are not implementation details.
