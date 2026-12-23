# Converge: MG-4172 (after implement; nothing compiled or run)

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
| SC-003 0 requests, no version, no existing file changed (the two SQLite helper files may appear; MG-4427) | as FR-005, FR-006 | CK; CL SHA-256 of one `--input` file | owed run; the whole song folder with `--project`: T022 |
| SC-004 dropped field caught on each route | CK withoutField | CK compareIsNotVacuous, both routes; CL scheme removal | none |
| Edge: locked song reviewed | FR reads only | CK commandReviewsLockedSong (T021, convergence) | owed run |
| Edge: empty and unknown sections | library form_specialist.cpp:326-345 | covered by MG-214's tests/unit/test_orch_form.cpp, not repeated | none |

Owed (open tasks): T018 (regenerate census.golden.json, tools.catalog.txt, command-catalog.md, cli-reference.md with
their own write commands; until then the docs link to `#studio-analyze-form-review` and the list checks are stale) and
T019 (the shared run, new configure). Risks for the run: the CK fixture's stored head may carry no plan (the oracle
assumes none); `orch.form.no_sections` gets exit 5 through one new line in exitCodeFor, which an exit-code table check
may want listed.

The analysis (findings and coverage) that held this table moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-evidence-1223/MG-4172/analysis.md.
