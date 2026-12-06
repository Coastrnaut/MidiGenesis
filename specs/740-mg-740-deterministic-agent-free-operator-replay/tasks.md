# Tasks: Deterministic agent-free operator replay (MG-740)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/replay.md, quickstart.md
**Tests**: required (test-first): `governance.r6_operator_replay_identity`, `governance.r6_operator_replay_detects`,
`cli.r6_operator_replay`.
**Gate**: implement starts only after MG-737 (feat/mg-701-amend1206) is reported done or on main (lead rule).

## Phase 1: Setup

- [X] T001 Merge main (with MG-737) into the group branch; confirm scripts/experiments/studio.py has transcript version 1, `op verify --chain` and rejected records
- [X] T002 [P] Write the frozen volatile list scripts/experiments/studio_volatile.json (`mg.r6.volatile/1`, version 1; record_fields, json_keys, path_anchors exactly as plan.md §Volatile list)

## Phase 2: Foundational

- [X] T003 Write tests/r6/operator/replay/replay_common.cmake (driver: records fixture sessions through `op studio` with the real hosts, always `--clock` and `--seed`: info, snapshot writing scratch output, a failing step, a rejected studio request) and tests/r6/operator/replay/replay.cmake (registers the three tests, included from tests/governance/CMakeLists.txt and tests/cli/CMakeLists.txt, only with Python 3, midigenesis_studio_core and midigenesis_ws); add the three scripts to tests/r6/end_user_paths/honesty-reasons.json; confirm the tests fail before implementation
- [X] T004 In scripts/experiments/studio.py: keep each child's stdout in `<session>/blobs/<sha256>` (run_child) and the anchored argv of each non-secret rejected request in `<session>/rejected.jsonl` keyed by the record sha256 (record shapes unchanged)

## Phase 3: User Story 1 - Re-execute with no agent (P1)

**Goal**: identical replay into a fresh folder with a per-step report. **Independent test**: governance.r6_operator_replay_identity.

- [X] T005 [US1] Write tests/r6/operator/replay/replay_identity.cmake: record a session, replay with `--fresh`, require outcome `replayed`, `identity_evidence` true, every step `identical`, rejections `identical`, report file present; chain-broken copy refused with exit 7 `op.replay.unverified` and nothing run; other-build copy exit 7 `op.replay.build_mismatch`, with `--cross-build` `cross_build` true and `identity_evidence` false; non-empty `--fresh` exit 7 `op.replay.fresh_not_empty`; print `r6_operator_replay_identity: OK`
- [X] T006 [US1] Implement in scripts/experiments/studio.py: chain verification before replay (refusal `op.replay.unverified`), build identity by `source_commit`, `preset`, `compiler`, `build_type` (refusal `op.replay.build_mismatch`, `--cross-build`), fresh scratch (new or empty; default `<session>/replay-scratch` recreated; operator-placed inputs copied with sha256)
- [X] T007 [US1] Implement the per-step engine in scripts/experiments/studio.py: template conformity (`op.replay.template`), re-execution through run_child with `{scratch}` = fresh scratch, comparison order exit, stdout_sha256, envelope_revision, envelope_content_hash, files, runner_result_sha256; content re-check with volatile keys removed and paths anchored; report `mg.r6.operator.replay/1` to `<fresh>/replay-report.json`; verdict record appended
- [X] T008 [US1] Implement the studio script check (after a `studio run ... --transcript T` step run `studio replay` on the recorded transcript; field `script_replay`) and the alias `studio.py replay <transcript.jsonl> [--fresh DIR] ...` in scripts/experiments/studio.py

## Phase 4: User Story 2 - Mismatches reported (P1)

**Goal**: planted defects named by step and field. **Independent test**: governance.r6_operator_replay_detects.

- [X] T009 [US2] Write tests/r6/operator/replay/replay_detects.cmake: (a) a step recorded without `--clock` → `replay_mismatch` at that seq with field `stdout_sha256` or `envelope_revision`; (b) the root fixture edited after recording → mismatch at the first step reading it; (c) a rejected request now valid (sidecar argv corrected) → rejection mismatch; (d) volatile-only difference passes and a non-volatile one fails (in-process check of the comparison function); print `r6_operator_replay_detects: OK`
- [X] T010 [US2] Implement rejected-request re-validation in scripts/experiments/studio.py (studio verb: catalog lookup and schema validation without starting a child; other verbs: option parsing; secret-like: `withheld`)

## Phase 5: User Story 3 - Provider census (P2)

**Goal**: only recorded mock/replay arms. **Independent test**: cli.r6_operator_replay.

- [X] T011 [US3] Write tests/r6/operator/replay/replay_cli.cmake: a driver session with consent and budget on a project, a `song create --provider mock:<script>` step, a `studio run --script` step and a step naming `--provider claude` (refused by the host when recorded); replay through the alias form; require the mock step identical, the script step's `script_replay` identical, the `claude` step refused by the census (`op.replay.provider_refused`), the report copied to the test work folder; print `cli.r6_operator_replay: OK` (implemented with a constructed `--provider claude` record appended and relinked into a copy of the session: recording it through the host would contact a provider, which the run forbids; the census refuses it before any child starts)
- [X] T012 [US3] Implement the provider census in scripts/experiments/studio.py (`--provider` values other than offline, `mock:`, `replay:` refuse the step before it runs)

## Phase 6: Polish

- [X] T013 [P] Write docs/lab/engineering/rounds/round6/operator/replay.md (deliverable) and update the replay row of docs/lab/engineering/rounds/round6/operator/op-cli.md
- [ ] T014 Regenerate pins (goldens_update CLASS=pins); test-count check gives Total Tests: 3; run the three tests
- [ ] T015 Write evidence under .autonomy/evidence/MG-740/ (command, exit code, log sha256, revision); checklists 0 unchecked

## Dependencies

T001 (MG-737 on main) blocks T004-T012. US1 before US2 and US3 (they reuse the engine). T002, T013 independent.

## Implementation strategy

MVP = US1 + US2; US3 completes the cli test. If MG-737 is not done when specify..tasks finish, stop after tasks and report.
