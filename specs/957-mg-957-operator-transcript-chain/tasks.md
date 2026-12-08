# Tasks: Operator transcript, the hash-chained transcript.jsonl (MG-957)

**Input**: Design documents from `specs/957-mg-957-operator-transcript-chain/` (spec.md, plan.md, research.md, data-model.md, contracts/transcript-files.md, quickstart.md)

**Tests**: requested by the spec (FR-008, FR-009): harness case `transcript` in tests/r6/r7/op_check.py and CTest `evidence.r7_op_transcript`.

**Group note**: builds on MG-956's op files (op.h, op_session.cpp, op_child.cpp, op_verbs.cpp); MG-958 replays the sessions written here.

## Phase 1: Setup

- [x] T001 Add a text-mode writer helper (each "\n" written as the platform line end: CRLF on Windows, LF elsewhere; Python `write_text`) and a binary writer to tools/evidence/op_session.cpp, declared in tools/evidence/op.h

## Phase 2: Foundational

- [x] T002 Implement `Session::append` in tools/evidence/op_session.cpp: each record gets `seq` (1-based, continuing the file), `prev_sha256` (64 zeros for the header, else the previous record's sha256) and `sha256` (sha256 of the record's CompactAscii canonical form without `sha256`); one LF-terminated line per record appended to transcript.jsonl; chain-head.txt rewritten with the last sha256 and no line end
- [x] T003 Implement `Session::records` (read transcript.jsonl lines as JSON) and session creation in tools/evidence/op_session.cpp: session.json (local paths, `json.dumps(indent=2, sort_keys)` form through the text-mode writer, never part of the chain), op.refused.session_exists, op.io.no_session

## Phase 3: User Story 1 - Byte-identical session records (P1) MVP

**Goal**: sessions written by the evidence tool are byte-identical to studio.py's.
**Independent Test**: the same synthetic requests with `--clock 2026-01-01T00:00:00Z --seed 7` recorded by both tools; transcript.jsonl, chain-head.txt, plan.json, catalog.json, inputs.jsonl, scratch-state.json, rejected.jsonl and blob names byte-identical.

- [x] T004 [US1] Write the header record in tools/evidence/op_verbs.cpp: kind header, schema mg.r6.operator.transcript/1, session, wrapper_version (studio.py's string), entry, plan_sha256, build (per program: version_sha256, source_commit, source_dirty, build_type, compiler, preset, binary_sha256_info), operator_guide_sha256, skills (path and sha256 of each .claude/skills/r6-*/SKILL.md, sorted), followed by the version children
- [x] T005 [US1] Write child records in tools/evidence/op_child.cpp: kind, verb, template, argv (anchored), cwd, exit, stdout_sha256, stdout_bytes, stderr_sha256, stderr_bytes, env_sha256 (sha256 of canonical {"PATH+": native Qt bin}), files (each scratch file new or changed in size or modification time while the child ran: path, sha256, bytes; sorted by path), runner_result_sha256, envelope_revision, envelope_content_hash (strings only, else null)
- [x] T006 [US1] Keep the sidecars in tools/evidence/op_child.cpp: blobs/<sha256> (binary) for stdout and output files, inputs.jsonl lines (binary; operator-placed scratch files with `after_children` and sha256, in Python sorted path order) and scratch-state.json (text mode, sorted keys)
- [x] T007 [US1] Write verdict records (verb, outcome, step) and rejected records (verb, code, arg_index) where studio.py writes them, and the rejected.jsonl line (record_sha256, verb, anchored argv) only when the request was not secret-like, in tools/evidence/op_verbs.cpp; nothing recorded before a valid existing session is known
- [x] T008 [US1] Write catalog.json (text mode) and plan.json (binary) as studio.py in tools/evidence/op_verbs.cpp
- [x] T009 [US1] Add the `transcript` case to tests/r6/r7/op_check.py: record the synthetic sessions (studio info, snapshot writing an output file, a failing step, a refused request, an operator-placed input; E93 plan and run on the planted root) once per tool into same-named sessions under separate session folders, and byte-compare every session file and blob name

## Phase 4: User Story 2 - Same verify verdict (P1)

**Goal**: `op verify` gives studio.py's verdict on sessions and tampered copies.
**Independent Test**: flipped byte, reordered pair, dropped line and appended line copies verified by both tools.

- [x] T010 [US2] Implement `op verify [--chain] [--schema]` through tools/evidence/transcript.h `verifyTranscript` (verified with records and head; chain_broken with step and reason; schema_invalid with step, reason and field; version 0 structure check; chain-head missing or different = op.chain.head at the last line) in tools/evidence/op_verbs.cpp
- [x] T011 [US2] Add the tamper copies and verdict comparison to the `transcript` case, plus a planted failing case (a tampered copy compared against the untouched verdict must fail the harness), in tests/r6/r7/op_check.py
- [x] T012 [US2] Register CTest `evidence.r7_op_transcript` in tests/evidence/CMakeLists.txt (same conditions and environment as evidence.r7_op_plan; PASS_REGULAR_EXPRESSION `r7_op_transcript: OK`)

## Phase 5: Polish

- [x] T013 Confirm no home-directory path, credential or model text in any session file written by the test (scan the recorded sessions in the harness) in tests/r6/r7/op_check.py
- [ ] T014 Build through the build token and run `ctest -R "^evidence\.r7_op_transcript$"` through the test token
- [ ] T015 Re-tick polish verification after the final `git merge main` and the targeted tests (a), (b), (c)

## Dependencies

- T001-T003 before the stories; US1 needs MG-956 T004-T009; US2 needs US1's sessions.

## Parallel Examples

- T009 (harness) in parallel with T004-T008 (C++).

## Implementation Strategy

MVP: append and child records (US1) byte-identical on studio info; then the remaining record kinds and sidecars; then verify (US2).
