# Tasks: `mg_evidence op plan/run/studio/status` (MG-956)

**Input**: Design documents from `specs/956-mg-956-mg-evidence-op-plan-run/` (spec.md, plan.md, research.md, data-model.md, contracts/op-cli.md, quickstart.md)

**Tests**: requested by the spec (FR-013, FR-015): one old-vs-new harness case `plan` in tests/r6/r7/op_check.py and CTest `evidence.r7_op_plan`.

**Group note**: MG-956..959 share the op module in tools/evidence (pipelined Spec Kit); the transcript writer (MG-957), replay (MG-958) and experiment verbs (MG-959) build on the files created here.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Add the op sources (op.h, op_session.cpp, op_child.cpp, op_verbs.cpp) to the mg_evidence target in tools/evidence/CMakeLists.txt and re-run `cmake --preset windows-msvc-ninja`
- [x] T002 [P] Add `Form::Spaced` (sorted keys, separators ", " and ": ", ASCII escapes, no indent; Python `json.dumps(doc, sort_keys=True)`) to tools/evidence/canonjson.h and tools/evidence/canonjson.cpp
- [x] T003 [P] Add a raw command hook (`Command::raw`: words passed unparsed, before the global `--json` strip and secret check) to tools/evidence/cli.h and tools/evidence/cli.cpp

## Phase 2: Foundational (blocks all stories)

- [x] T004 Declare OpError (exit key, code, message), the EXIT table {ok 0, internal 1, usage 2, io 3, validation 5, refused 7}, WRAPPER_VERSION (studio.py's string unchanged), the template table and the Session API in tools/evidence/op.h
- [x] T005 Implement option parsing (`parse_options`, `split_op_options`, VERB_OPTIONS, STUDIO_OPTIONS, value/list/flag kinds, op.usage.unknown_option/missing_value), repo-root discovery (first folder at or above the tool holding scripts/experiments/studio.py, else the current folder) and the interpreter (`MG_EVIDENCE_PYTHON`, else `python`, recorded as `{python}`) in tools/evidence/op_session.cpp
- [x] T006 Implement Session (name rule op.validation.session, sessions/root defaults, paths, anchors in studio.py order scratch, bin, sessions, root, repo, home; `anchor` and `expand`) and the `--clock` check (op.validation.clock) in tools/evidence/op_session.cpp
- [x] T007 Implement the child start in tools/evidence/op_child.cpp: `fill` of the template argv, the Qt bin folder from CMakeCache.txt `Qt6_DIR` prepended to PATH, start through `mg_evidence_poll exec --spec` (cwd, stdin, stdout, stderr files, 900 s timeout; a child that cannot start is op.io.no_binary exit 3; timeout = exit null with empty bytes, the declared difference)
- [x] T008 Implement version records in tools/evidence/op_child.cpp: last stdout line of `--version --json` (sourceCommit, buildType, compiler; absent = null), the preset from CMakePresets.json configurePresets binaryDir, binary_sha256_info, source_dirty
- [x] T009 Implement the dispatcher `runOp` in tools/evidence/op_verbs.cpp (verb table, op.usage.verb/unknown_verb, the catch-all op.internal exit 1 with `internal error: <type>: <text>` on stderr, refusals printed as `error: <message>` on stderr) and print the document with Form::Spaced plus LF; register `op` in tools/evidence/commands.cpp

## Phase 3: User Story 1 - Plan and run an entry (P1) MVP

**Goal**: `op plan Exx --dev-bin DIR` and `op run` give studio.py's documents, plan.json and runner argv.
**Independent Test**: E93 on the planted runner root through both tools; documents and plan.json equal.

- [x] T010 [P] [US1] Write the harness skeleton tests/r6/r7/op_check.py (`--case plan|transcript|replay|new-experiment`, `--evidence EXE`, `--bin DIR`, `--work DIR`; runs studio.py and the evidence tool side by side, compares stdout, exit and stderr; prints `r7_op_<case>: OK` only on a passing outcome) and the plan case for E93 on `python -I tests/r6/runner/plant.py --write-root DIR`
- [x] T011 [US1] Implement `op plan` (runner-dry-run child, steps from its output, plan.json, session create with session.json indented/sorted through text mode) in tools/evidence/op_verbs.cpp
- [x] T012 [US1] Implement `op run` (op.refused.no_plan, runner child with `--bin-root`, runner result.json `outcome`, attempts.jsonl `kind: call` keys program/config/args/exit, verdict record) in tools/evidence/op_verbs.cpp
- [x] T013 [US1] Implement `op status` (session, entry, records, children, has_plan, last_outcome) in tools/evidence/op_verbs.cpp

## Phase 4: User Story 2 - One studio command with a checked request (P1)

**Goal**: `op studio <words>` looks up the catalog, checks the parameters and records the child.
**Independent Test**: `op studio info --input SONG` and the planted bad requests give equal documents.

- [x] T014 [US2] Implement the catalog child and lookup (longest word match, op.io.catalog exit 3, op.usage.unknown_request) and `place_words` in tools/evidence/op_verbs.cpp
- [x] T015 [US2] Implement `check_value` / `validate` against params_schema (properties, required, additionalProperties, type, enum, pattern, minLength, maxLength; op.validation.params) and `--expect N` (op.usage.expect) in tools/evidence/op_verbs.cpp
- [x] T016 [US2] Implement `op studio` (studio template child, envelope revision/content_hash strings only, `--program`, `--bin`) in tools/evidence/op_verbs.cpp
- [x] T017 [US2] Add the studio cases (info on tests/fixtures/mgl/valid/reference_plan.json, unknown command, each schema breach) to tests/r6/r7/op_check.py

## Phase 5: User Story 3 - Refuse a secret-like argument (P1)

**Goal**: a secret-like word is refused with exit 5 before any child and never recorded.
**Independent Test**: each planted secret shape on each verb gives equal exit, code, message and records.

- [x] T018 [US3] Run the op secret check (tools/evidence/secret.h `secretLike` over the words, position counted from `op` = 0, code op.validation.secret_like, studio.py's message) first in `runOp` in tools/evidence/op_verbs.cpp, with the rejected record written by MG-957's writer when a session exists
- [x] T019 [US3] Add the secret cases (each shape, with and without a session) to tests/r6/r7/op_check.py

## Phase 6: User Story 4 - The command-line contract (P2)

**Goal**: every exit key and code equals studio.py's.
**Independent Test**: one planted case per exit code through both tools.

- [x] T020 [US4] Add the contract cases (unknown verb, unknown option, missing value, missing session, invalid name, invalid clock, no session, session exists, no plan) to tests/r6/r7/op_check.py, plus one planted failing case (a deliberately different expected document) that must make the harness fail
- [x] T021 [US4] Register CTest `evidence.r7_op_plan` in tests/evidence/CMakeLists.txt (only when Python3 and the midigenesis_ws and midigenesis_studio_core targets exist; BIN `$<TARGET_FILE_DIR:midigenesis_studio_core>`, MG_EVIDENCE_PYTHON set, PASS_REGULAR_EXPRESSION `r7_op_plan: OK`)

## Phase 7: Polish

- [x] T022 Build through the build token (Release, agent-ninja-release) with no C4127/C4702 warnings and run `ctest -R "^evidence\.r7_op_plan$"` through the test token
- [x] T023 [P] Confirm the Qt-free and network-free guard (mg_evidence link check) still passes and studio.py is unchanged (`git diff --stat main -- scripts/experiments/studio.py` empty)
- [ ] T024 Re-tick polish verification after the final `git merge main` and the targeted tests (a), (b), (c)

## Dependencies

- Setup (T001-T003) then Foundational (T004-T009) block all stories.
- US1 (T010-T013) is the MVP; US2 needs T009; US3 needs T009 and MG-957's rejected-record writer; US4 needs US1-US3 for the full case list.
- MG-957 (transcript writer) is built in the same files alongside T011-T016.

## Parallel Examples

- T002 and T003 (different files) in parallel.
- T010 (harness, Python) in parallel with T011-T013 (C++).

## Implementation Strategy

MVP: Setup, Foundational and US1 (plan and run on E93). Then US2, US3, US4 as increments, each closing with its harness cases.

## Phase 8: Convergence

- [x] T025 List the further declared differences in specs/956-mg-956-mg-evidence-op-plan-run/research.md and contracts/op-cli.md: studio.py stdout/stderr are text mode (CRLF on Windows) while mg_evidence writes LF (the harness reads CRLF as LF); the internal-error stderr type name differs (stderr not compared on exit 1); `op client-api` (the Python client generator, stays with studio.py) is not ported and answers op.usage.unknown_verb, per plan: Constitution VI (partial)
