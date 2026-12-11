---

description: "Task list for MG-1145 GEN adapter a, G1 census and G2 caps"
---

# Tasks: GEN adapter a, G1 census and G2 caps

**Input**: Design documents from `specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/gen-census.md, quickstart.md

**Tests**: required (constitution V, spec FR-011); tests are written first and must fail before the implementation.
All tests use planted tool sets, the mock adapter and the transport spy (0 real sends). No paid or provider command,
no key file. Builds and ctest only through the build and test tokens (quickstart.md); never during a quiet window.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Merge main into the group branch and confirm MG-1127, MG-1133 and MG-1134 code is present (mock adapter, request-byte bound and its refusal code, tool-subset option, `--tool-turns`); record the actual option and code names in a divergence note at the end of specs/1145-mg-1145-gen-adapter-a-g1-census-g2-caps/plan.md if they differ from the plan
- [ ] T002 Create the test folder and register `gen.census_digests` (tests/qt/gen/gen_census_digests.cpp) and `gen.serialized_caps` (tests/qt/gen/gen_serialized_caps.cpp) in tests/qt/CMakeLists.txt like `qt.real_song_resume_commits_once`: mg_qt_tests runner, linked to mg_real_validation, RUN_SERIAL TRUE, TIMEOUT 300, offscreen environment

## Phase 2: Foundational (blocks both stories)

- [ ] T003 Declare `GenCaps` (toolsPerRole 16 from `orch::kMaxRoleTools`, strictTools 20 from `ai::kMaxStrictTools`, optionalParameters 24, unionParameters 16, resultBytes default 16384 in 1024..65536, requestBytes from MG-1127, turnBound N), `GenRequestCounts`, `checkGenRequest(const Json& serializedBody, const GenCaps&, role, stage, requestIndex)`, `handlerDigest(source, entry, behaviourVersion)` and `censusSha256` in include/midigenesis/ai/gen_census.h (Qt-free; codes `gen.cap_exceeded`, `gen.turn_bound`, MG-1127's request-byte code)
- [ ] T004 Implement src/ai/provider/gen_census.cpp and add it to the mg_ai sources: counts from the parsed body's `tools` array (tools, strict tools, `ai::checkProviderSchema` optional and union counts over every strict schema plus the output schema, as toolloop.cpp does), request bytes, request index; handler digest = sha256 of `source\thandler_entry\tbehaviour_version\n`; census hash = sha256 of the canonical compact sorted LF document without `census_sha256`
- [ ] T005 Add `ToolIdentity` {source `registry`|`core_song_tool`|`harness`, handlerEntry, behaviourVersion, sideEffect `read`|`analyze`|`propose`, snapshotRead `draft_branch`|`base`|`stateless`|`workspace_session`} to `ClientTool` in include/midigenesis/ai/toolloop.h (not serialized; empty by default)
- [ ] T006 Fill `ClientTool::identity` in `buildRoleClientTools` in src/mcp/tools/role_tools.cpp from the registry `ToolSpec` (entry = MCP name, behaviourVersion = `ToolSpec::version`, side effect from the admission class, snapshot read per plan step 3); give each harness tool of the fullsong T arm a `k...BehaviourVersion` constant beside its handler in tests/tools/real_validation.cpp

**Checkpoint**: `core.role_tool_use` and `test_mcp_role_tools` still pass unchanged.

## Phase 3: User Story 1 - A census lists every offered tool with two digests (P1) MVP

**Goal**: `real_validation gen-census` writes one deterministic census (data-model.md) with 0 sends.

**Independent Test**: `gen.census_digests`.

- [ ] T007 [US1] Write failing tests in tests/qt/gen/gen_census_digests.cpp: (a) census on the T-arm options lists, for every (role, stage) in `draft`, `repair`, `critique`, each tool with every Tool-row field of data-model.md; (b) each `projected_schema_sha256` equals the sha256 of bytes that occur verbatim in the `qt::buildMessagesBody` output of that request; (c) two runs byte-equal and contain no timestamp or path; (d) planted schema change on one tool changes only that tool's schema digest and `census_sha256`; (e) planted behaviour-version change changes only that handler digest; (f) every `TransportSpyCounts` field 0, no key file opened (planted unreadable key path never touched); (g) non-projectable tool and duplicate name listed in `not_offerable` with a reason and exit 5; (h) a planted marker file `quiet-window` (in a temporary build-tokens folder) and, separately, the test override `MG_QUIET_WINDOW=E46` each give `gen.quiet_window`, exit 7, no file; (i) `--out` under a root listed in a planted `protected-roots.txt`, and separately under an `MG_PROTECTED_ROOTS` override entry, gives `gen.protected_path`, exit 7, no file; (j) `--key-file`, `--share`, `--provider`, `--mock`, `--dry-run` each exit 2 with `real.unknown_option`; (k) a workspace-session reader is listed with `snapshot_read` `workspace_session`, not refused
- [ ] T008 [US1] Add the command `gen-census` and its strict option row (`out`, the MG-1133 arm options, `tool-result-bytes`, `model`) to `optionNames`/`commandRow` and the dispatch in tests/tools/real_validation.cpp; it is not a branch of `cmdFullSong`
- [ ] T009 [US1] Implement `genRunAllowed()` in tests/tools/real_validation.cpp: the marker file `.claude/worktrees/build-tokens/quiet-window` in the main checkout (parent of `git rev-parse --git-common-dir`; the folder is replaced by a temporary one through a `testing::` hook in the in-process tests) exists, or the test override `MG_QUIET_WINDOW` is non-empty -> `gen.quiet_window`; `--out` or the running executable resolved (canonical path) under a protected root (absolute paths one per line in the marker file or the sibling `protected-roots.txt`; the test override `MG_PROTECTED_ROOTS`, `;`-separated, replaces the list) -> `gen.protected_path`; both print the code and reason on stderr, exit 7, write nothing
- [ ] T010 [US1] Implement `cmdGenCensus` in tests/tools/real_validation.cpp: build each (role, stage) request on the fixed census window (offline reference, first window) with MG-1133's subset and no provider chain; serialize with `qt::buildMessagesBody`; parse; fill entries, counts, Tool rows and `not_offerable`; run `ai::checkGenRequest` per entry into `failed_conditions`; header `schema` `mg.gen.census/1`, `binary_sha256`, `settings`, `caps`; write canonical bytes plus `census_sha256`; exit 0 or 5 (FR-012); no prompt text, key or path in the document (FR-013)
- [ ] T011 [US1] Add `testing::setCensusBinaryPath` to tests/tools/real_validation.h and use it in `cmdGenCensus` for `binary_sha256`
- [ ] T012 [US1] Build through the build token and run `gen.census_digests` through the test token until it passes

**Checkpoint**: US1 complete; census usable by research on mock settings.

## Phase 4: User Story 2 - The caps are checked on the serialized request (P1)

**Goal**: requests over any limit are refused before send on the GEN route; result, turn and request-byte bounds hold.

**Independent Test**: `gen.serialized_caps`.

- [ ] T013 [US2] Write failing tests in tests/qt/gen/gen_serialized_caps.cpp: (a) planted sets at exactly 16 tools, 20 strict, 24 optional, 16 union pass; (b) 17 tools, 21 strict, 25 optional, 17 union each refused with `gen.cap_exceeded` naming limit, count, role and stage, adapter sends 0, the mock fullsong run exits 7 before its first send with no retry; (c) a planted 16385-byte result at bound 16384 reaches the model as is_error `gen.result_too_large` with size and bound and the window continues; (d) `--tool-result-bytes` 1023 and 65537 exit 2; (e) with `--tool-turns N` and a loop configured for more requests, request N + 1 is refused `gen.turn_bound` (MG-1101 final turn counted inside N); (f) a body one byte over MG-1127's request-byte bound is refused before send; (g) options absent: mock fullsong requests (recorded by `testing::recordRequests`) and outputs byte-equal to the pre-feature baseline, and no `GenRequestGate` in the chain
- [ ] T014 [US2] Add `ToolLoopOptions::resultBoundBytes = 0` in include/midigenesis/ai/toolloop.h and implement it in src/ai/provider/toolloop.cpp: when > 0 and the handler content exceeds it in UTF-8 bytes, send is_error `gen.result_too_large: <size> bytes > bound <B>` with event note `result_too_large` and continue; 0 keeps today's `maxResultChars` clipping byte for byte
- [ ] T015 [US2] Implement `GenRequestGate` (ModelProvider decorator) in tests/tools/real_validation.cpp: serialize with `qt::buildMessagesBody`, parse, `ai::checkGenRequest`, refuse with `ai::failedResponse` before the inner send; `beginAttempt()` resets the request index; insert it inside the wire guard only when MG-1133's tool-subset option selects the T arm
- [ ] T016 [US2] Wire the GEN route options in tests/tools/real_validation.cpp: `--tool-result-bytes N` (strict 1024..65536, default 16384, recorded in the run settings) to `resultBoundBytes`; a `gen.cap_exceeded` before the first send ends the run with exit 7 and the code; `gen.turn_bound` and the request-byte refusal are recorded as the attempt's stop reason; `genRunAllowed()` also guards mock runs with GEN options
- [ ] T017 [US2] Build through the build token and run `gen.serialized_caps` through the test token until it passes

## Phase 5: Polish and cross-cutting

- [ ] T018 Run the regressions through the test token: `core.final_turn`, `core.role_tool_use`, `test_mcp_role_tools`, `test_real_validation_authz`, `test_real_validation_budget`, `test_real_validation_leaks`, `test_real_song_production`, the governance and docs group, and the tests of the touched areas (cycle-time rule 2); all pass unchanged (SC-005, FR-010)
- [ ] T019 [P] Update the codes comment in include/midigenesis/ai/toolloop.h and the header comment of tests/tools/real_validation.cpp (command list, `gen-census`, `gen.*` codes)
- [ ] T020 Record evidence for the gate: test logs, a sample mock census and its `census_sha256` under the run's evidence folder; tick tasks in this file as they land and commit after each logical unit

## Dependencies and execution order

- Phase 1 -> Phase 2 -> US1 and US2. US1 and US2 share only Phase 2 (`checkGenRequest`, `ToolIdentity`); US2's gate
  can be built after T004 without US1, but both edit tests/tools/real_validation.cpp, so they run one after the other.
- Inside each story: test first (T007, T013), then implementation, then the token-run.
- Successors: MG-1146 (G3/G4) and MG-1147 (G5-G7) start implement after this feature is reported done.

## Parallel opportunities

- T003/T005 (different headers) can be written together; T019 is parallel to T018.
- T007 and T013 (two new test files) can be drafted in parallel once Phase 2 headers exist.

## Implementation strategy

MVP is US1 (the census is what research needs to pin the tool set). US2 then makes runs match the census. Stop and
report after T018; no paid or provider run is part of this feature.
