# Analysis: MG-4172 (spec, plan, tasks at 09b3206a93)

## Findings

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| I1 | Inconsistency | HIGH | spec.md US1 scenario 1 | The spec names `midigenesis studio analyze form-review`, but studio commands run on `midigenesis_ws` (and `midigenesis_studio_core`); `midigenesis` has no `studio` group (src/CMakeLists.txt:128, src/cli_ws/CMakeLists.txt:24) | Name `midigenesis_ws studio analyze form-review` in the spec and contract |
| C1 | Coverage | MEDIUM | SC-003, FR-005; tasks T005, T012 | "Sends 0 requests" has no measured check; the plan only argues it from the default role context | Add to T005 and T012: `review.provenance.calls == 0`, `is_real_model == false`, `commentary` empty |
| C2 | Coverage | MEDIUM | SC-003 "0 bytes of the song folder"; T009 | CL reads an input file but does not prove it unchanged | Add to T009: the input file's SHA-256 is the same before and after the runs |
| C3 | Coverage | LOW | FR-009 "not added to any role's curated subset"; T016 | Stated in T016 but no test would notice the tool joining a subset | The census regeneration (T018) shows any subset change in its diff; add to T019 that the census diff adds only the `score.form` tool row |
| U1 | Underspecification | LOW | T013 | `candidate.create` arguments are not named | Implementer reads the tool's schema; the case only needs a candidate id of the same project |

No constitution conflict: offline (II), read only (III, IV), each test with a planted fault (V), names per MG-3551 (VII).

## Coverage table

| Key | Tasks | Test (case) | Gap |
|-----|-------|-------------|-----|
| AC-1 ownership read and named | spec Ownership decision; research R1 | none (reading) | none |
| AC-2 studio command and MCP tool give the review with bars and sections | T010-T011, T016 | CK commandEqualsLibrary, mcpEqualsLibraryAndCommand; CL | none |
| AC-3 the library's result unchanged | T010, T016 | CK commandEqualsLibrary, commandKeepsSongConstraints, mcpEqualsLibraryAndCommand (T004 fault self-check) | none |
| FR-001 command, branch head, envelope, text | T010-T011 | CK commandEqualsLibrary, commandReadsOnly; CL | I1 (executable name) |
| FR-002 MCP tool, envelope, not paged | T016 | CK mcpEqualsLibraryAndCommand, mcpCandidateIsReviewed | none |
| FR-003 `review` is the library JSON | T010, T016 | CK (text equality) | none |
| FR-004 label, 1-based bar, bars | library `bar = startBar + 1` (form_specialist.cpp:305, 486) | CK commandEqualsLibrary (bars 1, 5, 9) | none |
| FR-005 offline | T010, T016 (default RoleContext) | CK, after C1 | C1 |
| FR-006 read only | T010, T016 | CK commandReadsOnly, mcpNamesArePlain (score hash) | none |
| FR-007 failure codes, no partial review | T010, T016 | CK commandRefusesNoSections, mcpFailures | none |
| FR-008 MG-920 unchanged | none (no edit) | CL form-score help; core.r7_form_score, cli.r7_form_score in T019 | none |
| FR-009 catalogue and tool list; subsets unchanged | T011, T016, T018 | census, catalogue and interop checks in T019 | C3 |
| FR-010 names | T016 (`shown()`) | CK mcpNamesArePlain | none |
| SC-001 three reviews equal (plain names, no form constraint) | T010, T016 | CK mcpEqualsLibraryAndCommand | none |
| SC-002 A, B, A song: 3 sections, roles, scheme | T003 fixture | CK commandEqualsLibrary | none |
| SC-003 0 requests, 0 bytes changed | T010, T016 | CK commandReadsOnly; after C1, C2 | C1, C2 |
| SC-004 a dropped field is caught on each route | T004 | CK self-check; CL scheme-removed self-check | none |

Metrics: 13 requirement keys (3 AC, 10 FR) plus 4 SC; 20 tasks; every key has at least one task; ambiguities 0;
duplications 0; critical 0. Owed: T019 (nothing compiled or run).

## Remediation

I1, C1, C2 and C3 are applied in the next commit (spec, contract and tasks wording only; no FR or SC id changes).
