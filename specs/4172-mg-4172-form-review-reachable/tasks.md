# Tasks: The form review of a song from the studio command line and over MCP (MG-4172)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/form-review.md, quickstart.md
**Tests**: requested (tests first; each names the planted fault it must catch). Writing only in this slot: nothing is
built or run here; T019 is the owed run in the shared build.

Abbreviations: CK = `tests/core_standalone/mg4172_form_review_check.cpp` (Qt-free, in process); CL =
`tests/cli/studio/analyze_outputs/form_review_cli.cmake` (the real executables).

## Phase 1: Setup

- [X] T001 Register CK as `core.mg4172_form_review` in tests/workspace_bridges.cmake: `mg_test_program(mg_core_tests mg4172_form_review_check core_standalone/mg4172_form_review_check.cpp)`, `target_link_libraries(... PRIVATE mg_studio_cli mg_mcp mg_core)`, `mg_apply_flags`, PASS_REGULAR_EXPRESSION `mg4172_form_review_check: OK`, TIMEOUT 300
- [X] T002 Register CL as `cli.mg4172_form_review` in tests/cli/studio/analyze_outputs/analysis_outputs.cmake beside `cli.r7_form_score`, with `-DWS= -DCORE= -DEXAMPLES=${PROJECT_SOURCE_DIR}/examples -DWORK=`, PASS_REGULAR_EXPRESSION `mg4172_form_review_cli: OK`, TIMEOUT 600

## Phase 2: Foundational (test helpers in CK)

- [X] T003 In CK write the fixtures: `abaSong()` uses the proven fixture of tests/unit/test_orch_form.cpp (`hand()` MGL at PPQ 96: sections A, B, A2 of 2 bars, track LD ROLE lead, drums DR; `kTheme` placed in A and A2, `kOther` in B; energies 0.3, 0.6, 0.9 so A2 is the climax); `noSections()` the same song with `sections` cleared; `strangerNames()` the A, B, A song with a track named with a line break and a 65-character name (MG-3551); an in-memory store and test host as tests/cli/studio/edit/studio_edit_core_check.cpp does (`MemoryWorkspaceStore`, `commitAsPerson`, `st::Host::openProject`), and the MCP harness of tests/core_standalone/mcp_sent_names_check.cpp (open session, list, open project, then set `open.at(project).project` to the fixture)
- [X] T004 In CK write `oracle(const mgl::Project&, constraints)` = `formReviewToJson(analyseForm(buildSnapshot(project, constraints, 1, 0)))` and `sameReview(a, b)` comparing the dumped JSON text; and the planted-fault self-check `withoutField(review, "climax")`: `sameReview(oracle, withoutField(oracle, "climax"))` MUST be false (a comparator that ignores a dropped field fails the check)

## Phase 3: User Story 1 - the command line (P1)

**Goal**: `studio analyze form-review` gives the library's review of the branch head.
**Independent test**: CK cases T005-T008 and CL.

### Tests (first)

- [X] T005 [US1] CK case `commandEqualsLibrary`: `studio analyze form-review --project aba --json` exits 0; `result.schema == "mg.form_review/1"`, `result.branch == "main"`, `result.revision` is the head id; `result.review` equals `oracle` of the head (plan, score and the envelope's constraints) as text; 3 sections with `bar` 1, 3, 5 and `bars` 2; roles `theme`, `contrast`, `return` (A2 of A, exact); `scheme == "A B A"`; `climax == "A2"`; `result.review.provenance.calls == 0`, `is_real_model == false` and `commentary` empty (offline, SC-003). Planted fault: a handler that rebuilds the review field by field without `climax` (the T004 self-check proves the compare catches it)
- [X] T006 [US1] CK case `commandKeepsSongConstraints`: the A, B, A song with a `form` intent constraint holding the scheme `A A A` (committed as a `constraints` version) gives a constraint finding (`form.constraint`, violated) in `result.review`, equal to `oracle` with that constraint. Planted fault: building the library input with no constraints (the finding is missing)
- [X] T007 [US1] CK case `commandRefusesNoSections`: the no-sections song exits 5 with `error.code == "orch.form.no_sections"` and the envelope has no `result.review`; an unknown project gives the studio family's not-found code. Planted fault: returning the review with its `error` member set as a success (exit 0)
- [X] T008 [US1] CK case `commandReadsOnly`: the store's head id, branch list and version count are the same before and after three runs; the text form (run without `--json`) holds one line per section `A  bar 1, 2 bars: theme`, `A2  bar 5, 2 bars: return of A`, a `scheme: A B A` line and a `climax:` line. Planted fault: a handler that commits (the version count rises)
- [X] T009 [US1] CL: write tests/cli/studio/analyze_outputs/form_review_cli.cmake: run `${WS} studio analyze form-review --input ${EXAMPLES}/morning_canon.mgl --seed 1 --clock 2026-01-01T00:00:00Z --json` and the same with `${CORE}`: both exit 0 and print the same bytes; `result.schema` is `mg.form_review/1`; every `result.review.sections[i]` has `bar >= 1` and `bars >= 1`; `result.review.scheme` has one letter per section; the text run prints a `scheme:` and a `climax:` line; `studio --help --json` still lists `analyze form-score` (MG-920 unchanged) beside `analyze form-review`; the input file's SHA-256 is the same before and after the runs (SC-003). Planted fault: a copy of the JSON with `review.scheme` removed is compared with the original and MUST differ (the compare is not vacuous); prints `mg4172_form_review_cli: OK`

### Implementation

- [X] T010 [US1] Create src/cli/studio/studio_analyze_form_review.cpp: `cmdFormReview(Invocation&)` reads `inv.service.snapshot(inv.branch())`, builds `mgl::Project{plan or empty, score}`, `orch::buildSnapshot(project, envelope.constraints, revision.sequence, 0)`, `orch::analyseForm(snap)` with a default `RoleContext` (no provider); a review whose `error` is set fails with that code (no result); in src/cli/studio/studio_core.cpp `exitCodeFor` maps `orch.form.no_sections` to `kExitValidation` (5; without it the code falls through to 3); else result `{schema, branch, revision, review: formReviewToJson(review), text}`; the text form as contracts/form-review.md
- [X] T011 [US1] In the same file `addAnalyzeFormReviewCommand(Registry&)`: row `analyze form-review`, summary, `writes` null, exit codes {0,1,2,3,5}, catalogue params `{branch: string}` closed, output schema (schema const, branch, revision, review object, text), side effect `read`, base revision `optional`, one example; declare it in src/cli/studio/studio_core.h beside MG-920's and call it in src/cli/studio/studio_commands.cpp after `addAnalyzeFormScoreCommand(r)`; no CMake edit: src/cli/studio/studio_sources.cmake globs `studio_*.cpp` (a new configure is still needed)

## Phase 4: User Story 2 - MCP (P1)

**Goal**: `score.form` gives the library's review of an opened project or a candidate.
**Independent test**: CK cases T012-T015.

### Tests (first)

- [X] T012 [US2] CK case `mcpEqualsLibraryAndCommand`: over the real `McpServer`, `score.form` on the opened A, B, A project: not failed; `revision` is the opened revision, `candidate == false`; `review` equals `oracle(project, {})` as text and equals the command's `result.review` text for the same song (plain names, no `form` constraint: SC-001); `review.provenance.calls == 0`. Planted fault: a tool answer without `climax` (the T004 compare catches it)
- [X] T013 [US2] CK case `mcpCandidateIsReviewed`: a candidate put into the session's candidate map (id `c_` + 32 hex, the same project id) whose score has `kTheme` in B too gives `candidate == true` and the candidate's review (scheme `A A A`), not the head's. Planted fault: the tool reviewing the head when a candidate is named
- [X] T014 [US2] CK case `mcpFailures`: an unknown project gives `mcp.workspace.unknown_project`, a project not opened `mcp.inspect.not_open`, an unknown candidate `mcp.workspace.unknown_candidate`, a no-sections song `orch.form.no_sections`; none carries a `review`. Planted fault: a review returned with its `error` set as success
- [X] T015 [US2] CK case `mcpNamesArePlain`: the stranger-names song's `score.form` answer holds no line break, no escape character and no 65-character name (MG-3551), and the session's opened project is unchanged after the call (score hash). Planted fault: reviewing `project->score` instead of `shown()`

### Implementation

- [X] T016 [US2] In src/mcp/tools/inspection_tools.cpp add `ToolOutcome form(const Json& a, ToolContext& ctx)` after `sections`: `resolveTarget`; `mgl::Project p{t.project->plan, t.shown()}`; `orch::analyseForm(orch::buildSnapshot(p, {}, 1, 0))`; an `error` fails with that code; result `{revision, candidate, review: formReviewToJson(review)}`, not paged; register it in `registerInspectionTools` as `score.form` ("Form review of the song: sections with first bar and bars, roles, scheme, climax and findings"), the same target schema as `score.sections` without the page members, an output schema, `scoreCaps()`, `SideEffect::ReadOnly`; do not add it to any role's curated subset

## Phase 5: Polish

- [X] T017 [P] Add one line for `studio analyze form-review` to docs/cli/README.md and one for `score.form` to docs/mcp/README.md
- [X] T018 Regenerate in the shared build with each list's own write command (never by hand): tests/cli/studio/toolsafety/census.golden.json (`mg_core_tests r6_toolsafety_audit_check census tests/cli/studio/toolsafety/census.golden.json --write`), tests/fixtures/mcp/interop/tools.catalog.txt (tests/cmake/mcp_stdio_test.cmake `-DWRITE_TOOLS=`), tests/resources/generated/reference/cli/command-catalog.md (`mg_core_tests r6_studio_catalog_check docs tests/resources/generated/reference/cli/command-catalog.md --write`) and cli-reference.md (its generator) (done: in the combined build: census by its --write (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-regenA-census.log, only score.form added, 0d003ea710), tools.catalog.txt by mcp_stdio_test -DWRITE_TOOLS through cmake/goldens_update.cmake CLASS=mcp (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-goldens-update.log, tools_added=score.form, 04e0c32c4d), command-catalog.md and cli-reference.md by r6_studio_catalog_check docs and cli_reference --write through cmake/regen_generated.cmake (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-regenB-generated.log, 97fb867985))
- [X] T019 Owed run (shared build, new configure): `ctest -N -R "mg4172|r7_form_score|toolsafety|studio_catalog|interop"` first (an empty match is not a pass), then `ctest -R "^(core\.mg4172_form_review|cli\.mg4172_form_review|core\.r7_form_score|cli\.r7_form_score)$" --timeout 900`, the census, catalogue and MCP interop checks that list tools and commands, and `ctest --preset agent-ninja-product` (tests/ and CMake changed); the regenerated census diff adds only the `score.form` row and changes no role subset (FR-009) (done: core.mg4172_form_review and cli.mg4172_form_review both listed and passed in C:/GIT/MidiGenesis-tmp/big-gate-1223/logs/w1-t2.log (59237c219c, a new configure); the gate must show them again)
- [X] T020 Converge table in specs/4172-mg-4172-form-review-reachable/converge.md (each FR, SC and AC with file and line or test, or the gap); restore .specify/feature.json to main's value

## Dependencies

- T001-T004 before every test case; tests (T005-T009, T012-T015) before T010-T011 and T016.
- US1 and US2 share only CK; US2's T012 compares with the command, so it needs T010.
- T018 needs T011 and T016; T019 needs all of them.

## Parallel examples

- T009 (CL) and T017 (docs) touch separate files from CK and can be written beside T005-T008.
- T016 (MCP) and T010-T011 (command) touch separate source files.

## Implementation strategy

MVP is US1 (the command); US2 follows in the same branch. Both are small; one shared run covers both.

## Phase 6: Convergence

- [X] T021 Add CK case `commandReviewsLockedSong`: the A, B, A song with section B and track LD locked (committed by the person) reviews with exit 0 and the same review as the unlocked song; planted fault: a handler that refuses locked songs per spec Edge Cases "a song locked by another writer can still be reviewed" (missing)
- [X] T022 Test (small-tests list, group A, lead 2026-12-23): make a song folder with the ws program, list every file with its SHA-256, run the form review with `--project` on it, list again: no existing file changed, renamed or removed; the only new files allowed are workspace.sqlite-shm and a workspace.sqlite-wal of 0 bytes; 0 requests and no new version (SC-003 as narrowed on 2026-12-23 after the measurement with 751711186f; nothing left behind at all is MG-4427). Today only one `--input` .mgl file is hashed (reader EE, rechecks/read-ee-gate1.md item 3). If it is red, that is a product fault: the lead decides anew -> done: cli.mg4172_form_review passed (form_review_cli.cmake: every file of the song folder with its SHA-256 before and after, only workspace.sqlite-shm and an empty -wal allowed) (trial 3 of gate MG-1807, 9aa95966ed, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T192043Z/test-release.log)

## Phase 7: Convergence

- [x] T023 (gate 30, run 20261230T205951Z at 1071ab1513, C:/GIT/MidiGenesis-tmp/evidence-backup-g30/test-product.log, sha256 cd67b8a57e: cli.mg4172_form_review no. 6323 and core.mg4172_form_review no. 5647 Passed) Test the named failure codes of FR-007 on both routes: on the command line an unknown `--branch` gives `ws.service.branch` (exit 2), a folder that does not exist `ws.cli.not_found` (exit 3) and a folder without a song workspace `ws.cli.not_workspace` (exit 3), each with no `result.review` (the real `midigenesis_ws` in tests/cli/studio/analyze_outputs/form_review_cli.cmake; the CK stub at tests/core_standalone/mg4172_form_review_check.cpp:357-358 checks only "some code"); over MCP `score.form` with an unknown session gives `mcp.workspace.unknown_session` and a candidate of another project `mcp.inspect.candidate_mismatch`, no review per FR-007 (partial) (written 2026-12-25; not built)

## Gate 4c review (2026-12-25)

- T023 open: form_review_cli.cmake does not test ws.service.branch, ws.cli.not_found or ws.cli.not_workspace, and no MCP test checks mcp.workspace.unknown_session or mcp.inspect.candidate_mismatch for score.form (FR-007 partial).
