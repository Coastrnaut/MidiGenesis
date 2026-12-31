# Implementation Plan: Handed-off work launches on its approved route, and its first result says so (MG-2518)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

MG-461 (`include/midigenesis/orchestration/provider_handoff.h`, `src/orchestration/provider_handoff.cpp`) previews and
applies a handoff by reassigning tasks through `ResumeRouter::switchProvider` (resume_routing.cpp:80-109) and stops
there; its test (tests/core_standalone/provider_handoff_check.cpp) asserts `assignment.providerProfile` only, and the
MG-1289 runner that starts tasks on their route lives in tests/core_standalone/notice_handoff_offline_check.cpp:97.
This feature adds:

1. **Approval record**. `applyHandoff` (provider_handoff.cpp:157) appends, after the last switched task, one session
   event `orch.handoff.applied` (subject = session id) in its own write transaction: approval id, actor, time, scope
   (session, role, keys, target profile/model, per moved task its id, key, new assignment version, previous profile,
   base revision and context hash from `HandoffContextSummary`, budget label) and `scope_sha256` = `sha256Hex` of the
   canonical scope JSON. `HandoffResult` gains `approval`. A reader `handoffApprovals(store, session)` returns them
   oldest first.
2. **Launch step**. New `include/midigenesis/orchestration/task_launch.h` + `src/orchestration/task_launch.cpp`
   (sources are globbed, src/CMakeLists.txt:19): `launchAssignedTask(song, sessions, request, resolver, work, ids)`.
   It loads the task (`SessionService::load`, `SessionTaskView.assignment/assignmentVersion`), refuses done
   (`orch.launch.done`), in progress (`orch.launch.in_progress`) and unresolved tasks (`orch.launch.unresolved`, the
   same journal/loop checks as resume_routing.cpp:93-104), resolves the route only from the current assignment through
   the host's `ProviderResolver` (`orch.launch.not_configured`, no fallback), rechecks consent for a provider route
   (`orch.launch.consent`), matches the approval (named and not matching → `orch.launch.stale_route`), moves the task to
   running through the MG-357 lifecycle (system), calls the role `work` with that provider only, and stores the result
   with `storeIngestedCandidate` (candidate_store.h:99) using provenance stamped by the launcher: role, route profile,
   model, mock (provider kind Mock), and the handoff stamp. Failures move the task to failed (system) and send nothing
   more; no retry, resend or switch.
3. **Handoff provenance**. `CandidateProvenance` (candidate_store.h:36) gains `std::optional<HandoffStamp> handoff`
   {approval id, assignment version, scope hash} as its LAST member (positional `CandidateProvenance{...}` initialisers
   exist in parallel_roles.cpp:528, contextual_actions.cpp:706, revision_request.cpp:344, candidate_store.cpp:190 and
   tests); `candidateRecordToJson` (candidates/candidate_store.cpp:139) / `candidateRecordFromJson` (line 175)
   write and read `provenance.handoff` only when present (as MG-3798 does for `servedModel`), so older records keep
   their bytes.
4. **CLI read-out**. New read-only studio CLI row `handoff show --project <dir> --session <id> [--json]` in
   src/cli/studio/studio_provider.cpp (after the `budget` rows, which now end with MG-2529 `budget uncertainty`, MG-2725
   `budget verify` and MG-2529 `budget breaker-reset` at lines 1031-1127) prints the approvals; candidate output
   that serializes provenance shows the handoff block automatically.

## Plan revision (2026-12-22, slot 1, feat/r7-g010-privacy)

Redone through /speckit-plan before implement, at the lead's request, against the current code. FRs, SCs and
Clarifications are unchanged; the design (approval event, launch step, handoff provenance, `handoff show`) stands, as no
code contradicts it. What changed:
- Line references re-verified and corrected: `switchProvider` is resume_routing.cpp:80-109 (was 85-110); `applyHandoff`
  is provider_handoff.cpp:157 (was 155; tasks.md T008 still says 155, read it as 157); the journal and loop checks are
  resume_routing.cpp:93-104 (unchanged); candidate_store.h:36 and :99, candidate_store.cpp:139 and the MG-1289 runner at
  notice_handoff_offline_check.cpp:97 are unchanged.
- studio_provider.cpp now also holds the MG-2529 (`budget uncertainty`, `budget breaker-reset`, guards on `budget set`,
  `budget check --calls`) and MG-2725 (`budget verify`) rows from this group branch; `handoff show` goes after
  `budget breaker-reset`, and the interface index is regenerated once for all of them.
- `HandoffStamp handoff` is the last member of `CandidateProvenance` (after MG-3798 `servedModel`), because several
  callers build the struct positionally; the launcher sets `servedModel` with `withServedModel` (candidate_store.h:46).
- provider_handoff.cpp has no event writer today: the approval event is appended through one `store().write()`
  transaction with `appendEvent` (as the MG-485 ledger does) and hashed with `sha256Hex` (core/project.h).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core orchestration (`provider_handoff`, `resume_routing`, `session_service`,
`task_assignment`, `candidate_store`), workspace (`request_journal`, `durable_tool_loop`, `store`), ai (`provider.h`);
studio CLI `src/cli/studio/studio_provider.cpp`
**Storage**: no migration: approvals are `orch.handoff.applied` events; provenance lives in the candidate record JSON
**Testing**: new program `handoff_launch_check` (tests/core_standalone/) registered in tests/privacy_provider.cmake as
`backlog.r8_245.ac01` (launching path preserves completed work) and `backlog.r8_245.ac02` (first-result provenance);
CLI test `cli.r8_245_handoff_show`; existing `core.provider_handoff` and
`backlog.cap_0003.ac01_fail_middle_role_handoff_offline` unchanged and passing
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core, CLI and MCP
**Performance Goals**: none beyond existing (launch adds one session read and one candidate write)
**Constraints**: mg_core Qt-free and network-free; zero outbound connections in tests (MemoryWorkspaceStore, scripted
providers of kind Mock); no prompt, response, credential, e-mail or path stored; no silent fallback, switch or resend
**Scale/Scope**: about 200 lines in task_launch.cpp, 60 in provider_handoff.cpp, 20 in candidate_store.cpp, one CLI
row, one test program

## Constitution Check

- I/II Qt-free, offline core: launch, approval and provenance in mg_core. PASS
- III Safe optional integrations: consent rechecked before the first call; unresolved route refused, never replaced;
  nothing resent. PASS
- V Proportionate verification: one program with planted MG-461-behaviour cases that fail; MG-461 and MG-1289 tests
  unchanged as regression. PASS
- VI Honest quality: mock results labelled mock; provenance names only the route used. PASS
- VII Privacy: ids, versions and hashes only; the context is referenced by its hash. PASS
- Studio 2.0: the person's decision is durable and attributable; results traceable to it. PASS

Post-design re-check: PASS (no new dependency, no migration, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/2518-mg-2518-extends-mg-461-provider-handoff-ui/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/handoff-launch.md
└── checklists/requirements.md, checklists/handoff-launch.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/provider_handoff.h    # HandoffApproval, HandoffResult.approval, handoffApprovals()
src/orchestration/provider_handoff.cpp                  # approval event after the switches
include/midigenesis/orchestration/task_launch.h         # LaunchRequest, ProviderResolver, LaunchWork, launchAssignedTask()
src/orchestration/task_launch.cpp                       # refusals, route, consent, approval match, stamping
include/midigenesis/orchestration/candidate_store.h     # HandoffStamp, CandidateProvenance.handoff
src/orchestration/candidates/candidate_store.cpp        # provenance.handoff JSON (only when present)
src/cli/studio/studio_provider.cpp                      # `handoff show` read row
tests/core_standalone/handoff_launch_check.cpp          # backlog.r8_245.ac01, ac02
tests/cli/studio/handoff_show/                          # cli.r8_245_handoff_show
tests/privacy_provider.cmake, tests/cli/CMakeLists.txt, tests/governance/gate_core_step/core-step-dropped-tests.tsv
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated for the new CLI row
```

**Structure Decision**: one new orchestration unit for the launch step; extend handoff and candidate store in place.

## Splits

- GUI split (studio window slot, new id needed): the studio's session continuation calls `launchAssignedTask`, and
  the handoff dialog and candidate views show the approval and the handoff provenance
  (src/gui/provider_handoff_dialog.cpp, src/gui/composer_session.cpp).

## Complexity Tracking

None.

### Converge table (read 2026-12-22, slot 1)

TL = src/orchestration/task_launch.cpp; PH = src/orchestration/provider_handoff.cpp; CS = src/orchestration/candidates/candidate_store.cpp; HL = tests/core_standalone/handoff_launch_check.cpp (ac01 route, ac02 provenance); HS = tests/cli/studio/handoff_show/handoff_show_check.cpp. "pending run" = written after converge, not built yet.

| Item | Met by | Verdict |
|---|---|---|
| FR-001 | TL launchAssignedTask, the one launch step; HL | partial in use: no product caller yet (grep finds none outside TL). The studio's session continuation still runs its own path until the GUI split for slot 8 moves it here |
| FR-002 | TL:63-70 done, in_progress, unresolved and state refusals; TL:21-26 unknown request or tool-loop turn; HL ac01 0 sends | met |
| FR-003 | TL:82 route only from the current assignment through the host resolver; not_configured with no fallback; HL ac01 | met |
| FR-004 | TL:83-84 refuses without consent | partial: the launch step trusts the caller's consentConfirmed flag instead of asking the consent store itself; a caller that passes true without a check would send |
| FR-005 | PH recordApproval (one orch.handoff.applied event per apply, scope hash over the canonical JSON); HL ac02; HS | met |
| FR-006 | TL stamps HandoffStamp; CS:161-165 provenance.handoff; HL ac02 stampVerdict | met |
| FR-007 | model and profile from the route used (TL); the old profile is never copied; HL ac02 old-profile search | met |
| FR-008 | TL:97 stale_route for a named approval that no longer holds; TL:30 newest matching approval otherwise; HL ac02 | met |
| FR-009 | CS:161 handoff written only when set; HL "without a handoff" key set {mock, model, providerProfile, role}; core.provider_handoff and cap_0003 pass | met |
| FR-010 | approval and stamp hold ids and hashes only | met |
| FR-011 | HL CountingProvider (Mock), planted old-route launcher and unstamped result | met |
| FR-012 | `handoff show` approvals (src/cli/studio/studio_provider.cpp cmdHandoffShow), results with provenance (T016, pending run); HS | met by reading, run pending |
| SC-001 | HL ac01 routeVerdict | met |
| SC-002 | HL ac02 stampVerdict (handoff block equals the approval, old profile 0 times) | met |
| SC-003 | HL ac02 stale named approval refused, 0 sends | met |
| SC-004 | HL key set unchanged; MG-461 tests pass | met |
| US1 AC1-AC5, US2 AC1-AC6 | HL ac01 and ac02 cases as listed above | met |

Gaps to carry (new ids): the studio continuation calling launchAssignedTask (GUI split); the launch step checking consent itself (or taking a consent check function, not a flag).

Prepared T015 (final run, after the next build): build mg_core_tests and mg_studio_cli targets, regenerate the command catalog, CLI reference and interface index for the handoff show `results` field (MODE=write, then MODE=check), then run
`^(backlog\.r8_245\.ac0[12]|cli\.r8_245_handoff_show|core\.provider_handoff|backlog\.cap_0003\.ac01_fail_middle_role_handoff_offline|governance\.(interface_index|r6_test_honesty))$`,
fill the counts here, then converge again.

## Results

Results: the named tests passed in gate 32 (cd0451833d), backlog.r8_245.ac01 no. 6219, ac02 no. 6220, cli.r8_245_handoff_show no. 4490. (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB3.md, sha256 fd8a6bc80f, read at cd0451833d; log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log; boxes left open for a re-read)
