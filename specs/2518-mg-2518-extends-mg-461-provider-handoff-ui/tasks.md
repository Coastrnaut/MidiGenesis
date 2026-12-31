# Tasks: Handed-off work launches on its approved route, and its first result says so (MG-2518)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/handoff-launch.md

**Test regex (targeted run)**: `^(backlog\.r8_245\.ac0[12]|cli\.r8_245_handoff_show|core\.provider_handoff|backlog\.cap_0003\.ac01_fail_middle_role_handoff_offline|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2518-mg-2518-extends-mg-461-provider-handoff-ui/RESUME.md
- [X] T002 Create the check program skeleton tests/core_standalone/handoff_launch_check.cpp (argument ac01|ac02, prints "handoff_launch_check: OK"; MG-367 session fixture from tests/core_standalone/session_mode_fixture.h, memory store, two scripted providers of kind Mock that count sends) and register `backlog.r8_245.ac01` and `backlog.r8_245.ac02` in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "handoff_launch_check: OK", TIMEOUT 300)

## Phase 2: Foundational

- [X] T003 Add `HandoffStamp {approval, assignmentVersion, scopeSha256}` and `std::optional<HandoffStamp> handoff` to `CandidateProvenance` in include/midigenesis/orchestration/candidate_store.h; in src/orchestration/candidates/candidate_store.cpp (`candidateRecordToJson`/`FromJson`, line 139 on) write `provenance.handoff` {approval, assignment_version, scope_sha256} only when set ("64 lowercase hex", "assignment_version >= 1") and read it as optional, so records without it keep their bytes
- [X] T004 Declare `HandoffApproval` (schema `mg.handoff.approval/1`, fields per data-model.md: approval `ha_` + 16 lowercase hex, actor `user`, scope {session, role, keys, target {profile, model}, moved [{task, key, assignment_version, from_profile, base_revision, context_sha256}], budget}, scope_sha256) and `HandoffResult::approval` plus `handoffApprovals(ws::WorkspaceStore&, const ws::SessionId&)` in include/midigenesis/orchestration/provider_handoff.h
- [X] T005 Declare `LaunchRequest`, `LaunchResult`, `ProviderResolver`, `LaunchWork` and `launchAssignedTask(...)` with the contract comment (refusal codes orch.launch.done|in_progress|unresolved|not_configured|consent|stale_route|not_found; every refusal before work is called) in include/midigenesis/orchestration/task_launch.h

## Phase 3: User Story 1 - continuing after a handoff never re-sends finished work (P1)

**Independent test**: `backlog.r8_245.ac01`

- [X] T006 [US1] Implement `launchAssignedTask` in src/orchestration/task_launch.cpp: load the task through `SessionService::load` (`SessionTaskView.state`, `assignment`, `assignmentVersion`); refuse Succeeded with orch.launch.done ("done; its result is kept and it is never sent again"), Running/WaitingApproval with orch.launch.in_progress, unknown request or DecisionNeeded loop turn with orch.launch.unresolved (same checks as src/orchestration/resume_routing.cpp:93-104); route from the current assignment only: offline → provider null; else `resolve(profile)` non-null (orch.launch.not_configured, no fallback) and `consentConfirmed` (orch.launch.consent); move the task to running (system, MG-357 lifecycle: a queued task is first started to ready, as SessionService allows); call `work(base, provider)`; on ok store with `storeIngestedCandidate` (include/midigenesis/orchestration/candidate_store.h:99) using provenance {role, route profile, model, mock = provider kind Mock}; task → waiting_approval; on error task → failed, no retry
- [X] T007 [US1] Cases in tests/core_standalone/handoff_launch_check.cpp (`ac01`): done, running and queued bass tasks on route A, handoff to B via `applyHandoff`, continue every task through `launchAssignedTask`: done and running refused with no request (`requestCensus` unchanged for them), queued sent once to B, A's send count 0; an unresolved task refused with 0 sends; an unconfigured route refused with no fallback; consent withdrawn refused; offline handoff launches with no provider and no consent; planted case (a launcher that reads the pre-handoff profile, as the MG-461 synthetic runner would) makes A's count 1 and fails

## Phase 4: User Story 2 - the first result names its route and the approved scope (P1)

**Independent test**: `backlog.r8_245.ac02`, `cli.r8_245_handoff_show`

- [X] T008 [US2] In src/orchestration/provider_handoff.cpp `applyHandoff` (line 155): after the switches (and before returning an error mid-way, for the tasks already moved) append one `orch.handoff.applied` event (subject = session id) in its own write transaction with the `mg.handoff.approval/1` payload; `scope_sha256` = `sha256Hex` (include/midigenesis/core/project.h) of `scope.dump()`; approval id from `IdGenerator` ("ha_" + 16 lowercase hex); fill `HandoffResult::approval`; implement `handoffApprovals` (read-only, oldest first)
- [X] T009 [US2] In src/orchestration/task_launch.cpp: approval match: a named approval must list the task with the current assignment version and profile, else orch.launch.stale_route before work; unnamed: the newest approval listing the task stamps the result only when it matches; set `CandidateProvenance.handoff`; never copy `from_profile` into provenance
- [X] T010 [US2] Cases in tests/core_standalone/handoff_launch_check.cpp (`ac02`): one approval with the exact scope and a hash equal to an independent SHA-256 of its scope JSON; the moved task's first candidate carries profile B, model, approval id, assignment version and scope hash equal to the approval; the old profile string appears nowhere in the candidate record's provenance; a second handoff of the task then a launch naming the first approval → orch.launch.stale_route with 0 sends; a task launched without a handoff has provenance byte-identical to `candidateRecordToJson` of the pre-feature shape; mock label kept; a partial apply records only moved tasks; the approval payload has exactly the data-model keys and holds no prompt text, response, credential or path (FR-010); a budget refusal raised by the role work at send time leaves the task failed with no retry; planted case (stamp omitted or route from the old profile) fails
- [X] T011 [US2] New read row `handoff show --project <dir> --session <id> [--json]` (read class, no provider, prints `{"session", "approvals": [...]}`, unknown session → orch.session.not_found); check that the existing candidate read-out that serializes provenance shows `handoff` (FR-012) and name it in the CLI test in src/cli/studio/studio_provider.cpp next to the `budget` rows (near line 920)
- [X] T012 [US2] CLI test tests/cli/studio/handoff_show/ (`cli.r8_245_handoff_show`) on a planted workspace with one applied offline handoff, registered in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [X] T013 Add rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv where the core filter drops them; honesty entry in tests/r6/end_user_paths/honesty-reasons.json if a new driver program is used
- [X] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the `handoff show` row and the `mg.handoff.approval/1` schema literal (MODE=write then MODE=check, "0 defects"); document the command in docs/cli/README.md; update tests/cli/studio/parity/parity-map.json if the parity check lists the handoff dialog's read-out
- [ ] T015 Build the needed targets, run the test regex above, fill plan Results in specs/2518-mg-2518-extends-mg-461-provider-handoff-ui/plan.md, delete RESUME.md

## Dependencies

T001 → T002 → T003..T005 → US1 → US2 (T009 extends the launcher of T006; T008 can start with US1). T011 needs T008.
T013..T015 after both stories. Parallel: T003 (candidate_store), T004 (provider_handoff.h) and T005 (task_launch.h)
touch different files [can overlap]; T008 (provider_handoff.cpp) and T006 (task_launch.cpp) can overlap; cases T007 and
T010 share one file (sequential).

## Strategy

MVP is US1 (AC-1). US2 adds AC-2. Split: the studio's session continuation calling `launchAssignedTask`, and the
handoff dialog and candidate views showing the approval and handoff provenance (src/gui/provider_handoff_dialog.cpp,
src/gui/composer_session.cpp), need a new id in the studio window slot.

## Phase 6: Convergence

- [x] T016 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: cli.r8_245_handoff_show no. 4490 Passed; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, block 3, kept as reads-nightB3-fixed-1230.md, sha256 fd8a6bc80f) In src/cli/studio/studio_provider.cpp `handoff show` add, for every moved task of each approval, `results`: its stored candidates (orch::listCandidates) as record hash plus the provenance block of candidateRecordToJson, read-only; extend tests/cli/studio/handoff_show/handoff_show_check.cpp with a stored stamped result whose handoff block equals the approval and whose provenance has no old profile, plus a planted result without the stamp that the check rejects; regenerate the catalog, CLI reference and interface index per FR-012 (partial)

## Phase 7: Convergence

- [ ] T017 Call `orch::launchAssignedTask` (src/orchestration/task_launch.cpp:52) from every product session continuation (the studio's continuation in src/gui/composer_session.cpp and any CLI/MCP continuation), so a moved task is sent only on its current route, done and in-progress tasks are refused, consent is rechecked and the result is stamped; add a gate test that drives that entry point after a handoff, per FR-001, FR-002, FR-003, FR-004, FR-006, FR-007, FR-008, SC-001, SC-002, SC-003 (missing)
