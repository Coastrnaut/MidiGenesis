# Tasks: Operator agent-free replay with its normaliser, and op report (MG-958)

**Input**: Design documents from `specs/958-mg-958-operator-replay-normaliser/` (spec.md, plan.md, research.md, data-model.md, contracts/op-replay-cli.md, quickstart.md)

**Tests**: requested by the spec (FR-008, FR-009): harness case `replay` in tests/r6/r7/op_check.py and CTest `evidence.r7_op_replay`.

**Group note**: builds on MG-956 (templates, request checks, child start) and MG-957 (session files, append, verify).

## Phase 1: Setup

- [ ] T001 Add tools/evidence/op_replay.cpp to the mg_evidence target in tools/evidence/CMakeLists.txt and the replay/report verbs to the verb table in tools/evidence/op_verbs.cpp

## Phase 2: Foundational

- [ ] T002 Implement the Normalizer in tools/evidence/op_replay.cpp: read scripts/experiments/studio_volatile.json (`json_keys`, `presence_only_files`, `version`; a missing key is op.internal); drop json_keys at every depth; replace each anchor folder (session anchors plus the fresh folder as `{scratch}`; trailing slash removed) in both the forward-slash and the backslash form, matched as plain text ASCII case-insensitively, longest escaped-pattern first (studio.py's `re.escape` length order); after replacement turn backslashes into forward slashes in a string holding `{`; non-JSON bytes give no normal form; output CompactAscii canonical
- [ ] T003 Implement blob lookup (`blobs/<sha256>`, else a fallback file whose sha256 still matches) and `same_content` in tools/evidence/op_replay.cpp

## Phase 3: User Story 1 - Replay a recorded session without an agent (P1) MVP

**Goal**: `op replay` gives studio.py's printed result, replay-report.json and appended records.
**Independent Test**: each dev session (and its planted copies) replayed by both tools into each tool's own copy; outputs byte-equal.

- [ ] T004 [US1] Implement the replay phases in tools/evidence/op_replay.cpp in studio.py order: session root from session.json when `--root` is absent; chain verify (refuse anything but verified: exit 7 op.replay.unverified with the outcome, step and reason in the message, nothing run); `--fresh` new or empty (op.replay.fresh_not_empty), default `<session>/replay-scratch` emptied; version children of the replaying build; build fields source_commit, preset, compiler, build_type per recorded program (op.replay.build_mismatch unless `--cross-build`)
- [ ] T005 [US1] Implement `replay_inputs` and `place_input` in tools/evidence/op_replay.cpp: inputs.jsonl, or for an older session the scratch files no child wrote; each placed before the child it preceded by `after_children` ordinal, the rest after the last child; missing bytes = op.io.input exit 3
- [ ] T006 [US1] Implement `replay_step` in tools/evidence/op_replay.cpp: template fit (refused, field template, code op.replay.template), provider offline/mock/replay only (refused, field provider, code op.replay.provider_refused, recorded = provider), re-run through `run_child` with verb replay, compare exit, stdout_sha256, envelope_revision, envelope_content_hash, files (presence-only names compared by existence), runner_result_sha256 with volatile-only listing; `studio run --transcript T` steps also checked with `studio replay --transcript <copy>` (script_replay)
- [ ] T007 [US1] Implement `replay_rejections` and `revalidate` in tools/evidence/op_replay.cpp: rejected.jsonl by record_sha256; verdict identical or mismatch for op.usage.*/op.validation.* codes with a sidecar entry; withheld with reason secret_like, no_argv or session_state otherwise; revalidation runs no child
- [ ] T008 [US1] Assemble the report (schema mg.r6.operator.replay/1, session, chain_head, build {recorded, replaying, differs, cross_build}, volatile_version, fresh anchored, inputs, steps, rejections, outcome, first_mismatch, counts {steps, identical, rejections, withheld}, identity_evidence), write `<fresh>/replay-report.json` (indent 2, sorted, LF, binary), append version and replayed child records, then the replay verdict, in tools/evidence/op_replay.cpp
- [ ] T009 [US1] Add the `replay` case to tests/r6/r7/op_check.py: copy each recorded dev session for each tool, replay, byte-compare printed result, replay-report.json and transcript after replay; planted copies (rewritten output blob gives replay_mismatch field files; non-offline provider gives op.replay.provider_refused; tampered transcript gives exit 7 op.replay.unverified with no child)

## Phase 4: User Story 2 - Summarise a session (P2)

**Goal**: `op report` prints studio.py's fields.
**Independent Test**: report documents equal on each dev session.

- [ ] T010 [US2] Implement `op report` in tools/evidence/op_replay.cpp (session, plan_sha256, build, children seq/verb/template/exit/stdout_sha256, verdicts seq/verb/outcome/step, runner_result {sha256, outcome} of scratch/run/result.json or null)
- [ ] T011 [US2] Add the report comparison to the `replay` case, plus a planted failing case (a mismatching expected report must fail the harness), in tests/r6/r7/op_check.py
- [ ] T012 [US2] Register CTest `evidence.r7_op_replay` in tests/evidence/CMakeLists.txt (same conditions and environment as evidence.r7_op_plan; PASS_REGULAR_EXPRESSION `r7_op_replay: OK`)

## Phase 5: Polish

- [ ] T013 Confirm scripts/experiments/studio_volatile.json is unchanged (`git diff main -- scripts/experiments/studio_volatile.json` empty)
- [ ] T014 Build through the build token and run `ctest -R "^evidence\.r7_op_replay$"` through the test token
- [ ] T015 Re-tick polish verification after the final `git merge main` and the targeted tests (a), (b), (c)

## Dependencies

- MG-956 and MG-957 foundations first; T002-T003 before US1; US2 is independent of US1 apart from the session files.

## Parallel Examples

- T009 (harness) in parallel with T004-T008; T010 independent of T004-T008.

## Implementation Strategy

MVP: replay of an untouched studio info session; then inputs, rejections, script replay and planted copies; then report.
