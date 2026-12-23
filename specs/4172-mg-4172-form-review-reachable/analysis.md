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

## Converge (after implement; nothing compiled or run)

CK = tests/core_standalone/mg4172_form_review_check.cpp, CL = tests/cli/studio/analyze_outputs/form_review_cli.cmake,
FR = src/cli/studio/studio_analyze_form_review.cpp, IT = src/mcp/tools/inspection_tools.cpp.

| Key | Met by (file:line) | Test | Gap |
|-----|--------------------|------|-----|
| AC-1 ownership named | spec.md Ownership decision; research.md R1 | reading | none |
| AC-2 command and MCP tool with bars and sections | FR:41-59, FR:85-92, studio_commands.cpp:270; IT:262-276, IT:555-568 | CK commandEqualsLibrary (286), mcpEqualsLibraryAndCommand; CL | owed run T019 |
| AC-3 the library's result unchanged | FR:48, FR:56; IT:265-273 (`formReviewToJson` as is) | CK commandEqualsLibrary, commandKeepsSongConstraints (323), mcpEqualsLibraryAndCommand, mcpCandidateIsReviewed | owed run |
| FR-001 command, branch head (default main), envelope, text | FR:42-58, FR:22-38 (text), FR:90 printsText | CK commandEqualsLibrary, commandReadsOnly (361); CL | owed run |
| FR-002 MCP tool, envelope, not paged | IT:262-276, IT:555-568 (`targetSchema({})`, no page members) | CK mcpEqualsLibraryAndCommand, mcpCandidateIsReviewed (393) | owed run |
| FR-003 `review` is the library JSON | FR:56; IT:273 | CK text equality, planted climax drop (276) | none |
| FR-004 label, 1-based bar, bars | library form_specialist.cpp:305, 486-487 | CK commandEqualsLibrary (bars 1, 3, 5 of 2) | none |
| FR-005 offline | FR:47-48 and IT:266 (default RoleContext) | CK provenance.calls 0, is_real_model false, empty commentary | owed run |
| FR-006 read only | FR row `writes` null (FR:87); IT SideEffect::ReadOnly (IT:568) | CK commandReadsOnly, mcpNamesArePlain; CL input SHA-256 | owed run |
| FR-007 failure codes, no partial review | FR:49-51, studio_core.cpp:188 (exit 5); IT:267-269, resolveTarget codes | CK commandRefusesNoSections (346), mcpFailures (414) | owed run |
| FR-008 MG-920 unchanged | no edit to studio_analyze_form_score.cpp | CL `--help --json` lists both; core.r7_form_score, cli.r7_form_score in T019 | owed run |
| FR-009 catalogue and tool list; subsets unchanged | FR:65-80 catalogue; IT:555-568; role subsets are named lists (orch::roleToolSets), session tools inadmissible (role_tools.h) | census, catalogue and interop checks after T018 | T018 regeneration owed |
| FR-010 names | IT:265 (`shown()`); command reads the song's own names | CK mcpNamesArePlain (437) | owed run |
| SC-001 three reviews equal | as AC-3 | CK mcpEqualsLibraryAndCommand | owed run |
| SC-002 A, B, A: 3 sections, roles, scheme | fixture CK:63-112 (proven MG-214 unit fixture) | CK commandEqualsLibrary | owed run |
| SC-003 0 requests, 0 bytes changed | as FR-005, FR-006 | CK; CL SHA-256 | owed run |
| SC-004 dropped field caught on each route | CK withoutField | CK compareIsNotVacuous, both routes; CL scheme removal | none |
| Edge: locked song reviewed | FR reads only | CK commandReviewsLockedSong (T021, convergence) | owed run |
| Edge: empty and unknown sections | library form_specialist.cpp:326-345 | covered by MG-214's tests/unit/test_orch_form.cpp, not repeated | none |

Owed (open tasks): T018 (regenerate census.golden.json, tools.catalog.txt, command-catalog.md, cli-reference.md with
their own write commands; until then the docs link to `#studio-analyze-form-review` and the list checks are stale) and
T019 (the shared run, new configure). Risks for the run: the CK fixture's stored head may carry no plan (the oracle
assumes none); `orch.form.no_sections` gets exit 5 through one new line in exitCodeFor, which an exit-code table check
may want listed.
