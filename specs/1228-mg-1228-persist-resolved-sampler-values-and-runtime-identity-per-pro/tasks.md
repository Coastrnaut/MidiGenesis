# Tasks: Persist resolved sampler values and runtime identity per provider call (MG-1228)

**Input**: specs/1228-mg-1228-persist-resolved-sampler-values-and-runtime-identity-per-pro/
**Tests**: requested by the ledger acceptance (AC-1..AC-4): CTest `ai.call_identity`.

## Phase 1: Setup

- [X] T001 Create tests/ai/identity/identity.cmake (program call_identity_check linked to mg_core; CTest `ai.call_identity`, scratch dir in the build tree) and include it from tests/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare the record types in include/midigenesis/ai/call_identity.h: SamplerField (`requested` value | `provider_default`), RuntimeField (`known` value [+ source `file`|`server` for weights] | `unavailable` reason, "reason non-empty iff unavailable"), CallIdentityRecord (schema `mg.provider_call_identity/1`, call >= 1, provider, provider_kind, model, sampler{temperature, top_p, top_k, seed, max_tokens}, runtime{weights_sha256, runtime_name, runtime_version}), toJson/fromJson with the data-model validation ("weights value 64 lowercase hex")
- [X] T003 Implement them in src/ai/provider/call_identity.cpp

## Phase 3: User Story 1 + 4 - records written before the send, read back unchanged (P1)

- [X] T004 [US1] CallIdentityLog (append via platform::appendDurable, one line; error `identity.write_failed`; readAll with `identity.malformed` and the line number) in src/ai/provider/call_identity.cpp
- [X] T005 [US4] IdentityRecordingProvider decorator: resolve + append before `inner.send`; append failure returns a failed response (`identity.write_failed`) and never calls the inner provider
- [X] T006 [US1] resolveCallIdentity(call, name, kind, req, SamplerSettings, RuntimeIdentity) with max_tokens from the request; compatibleSampler(temperature, topP) and claudeSampler() helpers
- [X] T007 [US1] [US4] call_identity_check.cpp: two runs with changed defaults read back (AC-1); spy asserts the record exists when send runs, no prompt/system/key text in the log, 0 real sends, failing writer -> 0 sends (AC-4)

## Phase 4: User Story 2 - single-field variants (P1)

- [X] T008 [US2] weightsFromFile(path) (sha256File, source file; read failure -> unavailable with the error code) and serverWeights(hash) (64 hex only, else unavailable "server hash is not a SHA-256")
- [X] T009 [US2] call_identity_check.cpp: 7 single-field variants vs a base (only that field differs); weights hash equals the test's own SHA-256 of the planted file (AC-2)

## Phase 5: User Story 3 - unavailable with reason (P2)

- [X] T010 [US3] cloudRuntime() and a cloud-style mock run: 3 runtime fields unavailable with non-empty reasons, no field missing or empty (AC-3)

## Phase 6: Polish

- [X] T012 [US1] readAll returns the good records and the list of bad lines; a damaged line is kept; recovery check written (review finding 2; not run)
- [X] T013 [US1] Thread-safe log with a process lock; numbering continues from the file; checks written (review finding 3; not run)
- [X] T014 [US4] Layer `call_identity` in the shared provider factory, set by the studio window; factory and entry-point checks written (review finding 4; not run)
- [X] T015 [US4] No provider name or address in a record, names without typed user name and password, the refusal names the file and says what to do, the largest call number is refused; checks in call_identity_check.cpp and test_provider_factory.cpp (second review; written, not run)
- [X] T011 Build; run `ai.call_identity` and `^(governance|docs)\.` (run deferred to the final test run) (gate 4c review 2026-12-25: built in gate 4c build-release.log; ai.call_identity and ai.call_identity_context_length passed in test-product.log; the ^(governance|docs)\. part ran as the gate's product scope, all passed (decision 96, cycle-time rule 2))

## Dependencies

T001..T003 -> T004..T006 -> T007; T008 -> T009; T010 after T006. US2/US3 independent of each other.

## Implementation strategy

MVP = US1+US4 (record before send, read back). Then variants and cloud record. One build for the group.

## Outside converge (2026-12-25, outside reader, research; 76397bbd15): GAPS
- [X] T016 (gate 22 on b40115a3d4, C:/GIT/MidiGenesis/.claude/worktrees/gate/.autonomy/evidence/MG-1807/20261230T111809Z/test-product.log, sha256 67e8e96f51, all Passed, each with a check that one send leaves one record: test_claude_cli_studio_route no. 1480, cli.factory_cli_route no. 4367, cli.studio_critique_s5a_loopback no. 4537) Give the call identity log to the factories that send for real outside the window: src/qt/cli_studio_route.cpp:769 (StudioClaudeCli), src/qt/factory_cli_route.cpp:86 (ExperimentCli factory batch, log in the run folder) and src/cli_ws/studio_host.cpp:703 (StudioCliCritic); or record in an amendment why each is out of FR-001's scope; add one check per route that a send leaves one record (planted/fake program only)
- [x] T017 (a text; independent reader: met, C:/GIT/MidiGenesis-tmp/closeout/reads-g22-d.md part 4, sha256 2033239298, amendment read at 4c70fcd2d8; the owner's answer of 12-30 21:08, closeout/owner-answers-gate-17.txt: amendments/001.md corrects the wrong assumption and names the three routes with their log files) Correct the spec Assumption "the command-line studio commands ... send nothing" (studio_host.cpp StudioCliCritic sends to the local server) through amendments/001.md
- [X] T018 (same log: ai.call_identity no. 4473 Passed; its part "two programs, one log": 200 whole lines, numbers 1 to 200, none repeated) Add a two-process check to ai.call_identity (the test program started twice on one log, each appending N records): 2N whole lines, call numbers 1..2N with none repeated (FR-011)
- [ ] T019 (Music's review of a82f83b6c2) The factory treats identity.write_failed as a refusal that stops the run (factory.call_log_unwritable; nothing sent or booked, the other songs unstarted), and each route's write-failed message names its own folder instead of "next to the song library"; check with three songs and an unwritable log (amendments/001.md) 2026-12-30: the factory's stop and its message passed in gate 22 (cli.factory_cli_route, no. 4367); checks of the messages of the Claude Code route and the command-line critic were added today, not compiled. Open until a gate has run them.
