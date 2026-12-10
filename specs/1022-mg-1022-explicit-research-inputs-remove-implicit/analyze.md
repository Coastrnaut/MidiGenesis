# Specification Analysis Report: MG-1022

Artifacts: spec.md, plan.md, tasks.md (T001-T015), research.md, data-model.md, contracts/explicit-inputs.md,
constitution. Implementation not started (WIN start rule).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| U1 | Underspecification | MEDIUM | tasks.md T013; plan.md Project Structure | "the Round 8 repo_check batch file" is not named; the docs-reads check needs a batch file and possibly a parity record (governance.r6_repo_check_batch_parity flags a registered test without a record). | At T013 pick the existing Round 8 batch file if one is on round8/integ, else add `tests/repo_check/batches/r8-reader-docs.cmake` with a parity record whose only case is current-tree (a new check, no ported script); record the choice in tasks notes. |
| R1 | Risk | MEDIUM | research.md (captured help JSON) ; T014 | Captured help under tests/evidence/entries (e32, e47, e48, e52) records old schemas; an entry test comparing with live help would fail. | T014 runs those tests; a comparison with live help is reported as a finding, captures are not rewritten (records rule). |
| I1 | Inconsistency | LOW | spec.md FR-005 ("runbooks' command lines") vs T009 | Runbooks live under docs/lab/engineering; editing them is in scope only for command lines that name the six commands. | Keep T009's wording; no other docs edits. |
| C1 | Coverage | LOW | spec.md FR-004 (MCP schemas) | T008 covers the CLI and MCP schemas through the shared command rows; the MCP tool-list goldens may need the lead's regeneration. | Report under T014 with the command catalog. |

**Coverage Summary**

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 explicit options | Yes | T003-T007 | |
| FR-002 refusal by name, first | Yes | T002, T010 | |
| FR-003 no docs reads, constants removed | Yes | T003-T007, T015 | |
| FR-004 schemas | Yes | T008 | see C1 |
| FR-005 callers | Yes | T001, T009 | see I1 |
| FR-006 docs-reads check + planted case + dispositions | Yes | T012, T013 | see U1 |
| FR-007 synthetic only, holdout safe | Yes | T010, header of tasks.md | |
| SC-001 | Yes | T010 | |
| SC-002 | Yes | T010 | 8 cases = 8 contract rows |
| SC-003 | Yes | T012 | |
| SC-004 | Yes | T001, T009, T014 | |

**Constitution Alignment Issues**: none. mg_core stays Qt-free; the experiment Python changes are argument passing only
(within the scripts/experiments rule); no records rewritten; offline; holdout never read.

**Unmapped Tasks**: none (T014/T015 are verification of SC-001..SC-004 and FR-003).

**Metrics**: 7 FR + 4 SC = 11 requirements; 15 tasks; coverage 100%; ambiguity 0; duplication 0; critical 0.

## Next Actions

No CRITICAL or HIGH findings. Implementation stays parked until the lead's go after Sat Dec 12 23:59 EST (WIN); then
`/speckit-implement`, resolving U1 and R1 inside T013/T014.
