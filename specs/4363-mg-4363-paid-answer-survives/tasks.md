# Tasks: A paid answer survives every way song create and provider send end

**Input**: Design documents from `specs/4363-mg-4363-paid-answer-survives/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/studio-output.md, quickstart.md

**Tests**: requested (lead: tests first, red for the right reason on today's code, each with a fault that can be planted).
They are written (b1f0d337f2, 26785c58cc) and not yet built; a test task is ticked only from a test log.

## Phase 1: Setup

- [X] T001 Write the five core.mg4363.* tests first (throw, sweep, out, prose, stdout) in tests/cli/studio/song/paid_answer_check.cpp and register them in tests/core/CMakeLists.txt (written in b1f0d337f2 and 26785c58cc, not built) (reader tick00, 2026-12-24: tests/core/CMakeLists.txt:1689-1700; core.mg4363.answer_after_exception, .answer_after_write_failure, .answer_after_out_failure, .prose_answer_shown, .answer_stdout_fails Passed, gate 2)
- [x] T002 The red check: each of the 22 planted faults of this feature, built alone, turns its own core.mg4363 mode red (spec-handover/MG-4363-plants-run-2026-12-24/results.tsv: 22 rows, every one "yes", one log per plant). The red-4363.log first named here was never kept (reworded 2026-12-26 as the closeout read asked; open for the reader's second look) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look"; from the plant logs: results.tsv, 22 plants, each "yes", each run alone with a core.mg4363 mode red)
  Open (2026-12-25): this run on the old code was never made and red-4363.log does not exist. Shown red instead, on the finished code: the planted faults, C:/GIT/MidiGenesis-tmp/spec-handover/MG-4363-plants-run-2026-12-24/results.tsv.

## Phase 2: Foundational (the holder; blocks every story)

- [X] T003 Add `ArrivedReply` and `ArrivedReplies` (fields as in data-model.md: text, bytes, sha256, stop_reason, turn, usable, kind cut/prose/whole, inResult; replies, keptDraft, on) and `Invocation::arrived` to src/cli/studio/studio_core.h; `received()`, `earlier()` and the marker blocks of contracts/studio-output.md in src/cli/studio/studio_core.cpp (reader tick00, 2026-12-24: src/cli/studio/studio_core.h:328, :340, :381; studio_core.cpp:503-534)
- [X] T004 Record a delivered reply with text in `dispatchProvider` right after the send, before the settle, only when `inv.arrived->on` (src/cli/studio/studio_provider.cpp); remove `Invocation::cutReply` and `withCutReply`, and keep `receivedReply` and `cutReplyNote` for MG-4205 (reader tick00, 2026-12-24: src/cli/studio/studio_provider.cpp:531-547; studio_core.cpp:700)
- [X] T005 Declare the holder before the try in `run()` and `executeRequest()` and pass it to the Invocation; `emit` and `finish` set `received` / `received_earlier` (json) or print the blocks (plain) for replies that are neither inResult nor kept, and `draft` or the kept sentence when they are kept (src/cli/studio/studio_core.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_core.cpp:780-781, :1398, :503-514)

## Phase 3: User Story 1 - An answer is never thrown away by an error after it arrived (P1)

**Goal**: exceptions and failed store writes after the send show or keep the answer; a rerun sends nothing.
**Independent Test**: core.mg4363.answer_after_exception, core.mg4363.answer_after_write_failure

- [X] T006 [US1] The catch blocks of `run()` and `executeRequest()` emit with the holder and the FR-005 message when a reply has arrived ("the provider's reply had arrived and is returned with this error; it was booked once and nothing was resent"); otherwise today's message (src/cli/studio/studio_core.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_core.cpp:536-544, :1386-1391, :1476-1477; core.mg4363.answer_after_exception Passed)
- [X] T007 [US1] song create switches recording on, marks its replies kept with the draft once `saveRec("plan")` succeeded with a model plan, and leaves a reply after a fallback to the runner (unmarked, so a later error still returns it); drop its own cut-only text branch (src/cli/studio/studio_song.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_song.cpp:777-779; core.mg4363.answer_after_write_failure Passed)
- [X] T008 [US1] Resume rule (FR-010): a flow attempt with a stored proposed result and a flow record before the plan step is refused as `studio.song.uncertain` unless `--abandon-uncertain`; the message names the option (src/cli/studio/studio_song.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_song.cpp:567-597)
- [X] T009 [US1] provider send switches recording on and marks its reply inResult when it returns `reply` (src/cli/studio/studio_provider.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_provider.cpp:531-547; core.mg4363.answer_after_exception Passed)

## Phase 4: User Story 2 - The run file of provider send can't cost the answer (P1)

**Goal**: the `--out` place is checked before the send; a failed write after it shows the answer and names the file.
**Independent Test**: core.mg4363.answer_after_out_failure

- [X] T010 [US2] Add `Invocation::checkOutputPlace(path, OutputSave*)` with `writeOutput`'s three checks, plus the FR-006 probe (create a probe file next to the target and remove it at once; the save's `failAt == Create` makes it fail), and call the three checks from `writeOutput` (src/cli/studio/studio_core.h, src/cli/studio/studio_core.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_core.h:416, studio_core.cpp:399, :431)
- [X] T011 [US2] provider send calls it (probe included) before the reservation, with ". Nothing was sent" appended; it saves the run file with `Host::exportFaults.manifestSave` as its test switch; a failed save after the send returns `studio.io.output` naming the file ("the run file <path> was not written (<reason>); the reply is shown above and nothing was resent") (src/cli/studio/studio_provider.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_provider.cpp:660-669; core.mg4363.answer_after_out_failure Passed)

## Phase 5: User Story 3 - A prose answer is shown as it came (P2)

**Goal**: a reply that is not a JSON object is shown, marked not usable, booked once.
**Independent Test**: core.mg4363.prose_answer_shown

- [X] T012 [US3] Record the prose reply as kind prose, `usable: false` (it reaches the holder through T004); provider send and song create no longer drop it (src/cli/studio/studio_provider.cpp, src/cli/studio/studio_song.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_provider.cpp:547; core.mg4363.prose_answer_shown Passed)
- [X] T013 [US3] Write specs/4205-mg-4205-cut-reply-is-named-by-song-create/amendments/001.md (the prose expectation changes; names MG-4363 and FR-008) and change the expectation at tests/cli/studio/song/song_flow_check.cpp:660-661 to the prose block (reader tick00, 2026-12-24: specs/4205-mg-4205-cut-reply-is-named-by-song-create/amendments/001.md; tests/cli/studio/song/song_flow_check.cpp:666-672)

## Phase 6: User Story 4 - A failed standard output is never silent (P2)

**Goal**: exit 3 and one sentence on standard error, naming a reply that could not be shown.
**Independent Test**: core.mg4363.answer_stdout_fails

- [X] T014 [US4] `emit` flushes and checks standard output; on failure it writes the FR-011 sentence (with the reply's bytes and SHA-256 when a reply is neither seen nor kept) and returns exit 3 (`studio.io.stdout`) (src/cli/studio/studio_core.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_core.cpp:761-762; core.mg4363.answer_stdout_fails Passed)

## Phase 7: Polish & Cross-Cutting

- [X] T015 Output schemas of provider send and song create in the catalog gain `usable` and `received_earlier`; the message of `cutReplyNote` stays true (src/cli/studio/studio_provider.cpp, src/cli/studio/studio_song.cpp) (reader tick00, 2026-12-24: src/cli/studio/studio_song.cpp:1128)
- [x] T016 Read the mock scripts and goldens of the registered experiments that call these commands (scripts/experiments e14, e15, e36, e42, e65; tools/evidence/entries); if any registered output moves, stop that part and tell the lead (ticked 2026-12-26 from the outside closeout read of 2026-12-26, section B, which confirms it: research's reading JPEND/G-code.md:81-93, and the reader's own search of the five scripts and entries: none reads received, received_earlier or usable)
  Read on 2026-12-25 (no log, the box stays open for a reader): e14 reads the run manifest only (outcome, error_code, provider_calls, form_check, attempt) and the exit code; e15 the payload categories and endpoints; e36 calls toolsafety commands; e42 and e65 run offline. None reads received, received_earlier or usable, so no registered output moves.
- [X] T017 Build through the build token (mg_core_tests, midigenesis_ws, midigenesis) and run the quickstart regex; save the log to C:/GIT/MidiGenesis-tmp/agent-alias-scratch/test4363.log (waits for the lead's wake-up) (reader tick00, 2026-12-24: gate 2, .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, core.mg4363.* Passed)
- [X] T018 Write each [planted: ...] of paid_answer_check.cpp as a patch C:/GIT/MidiGenesis-tmp/agent-alias-scratch/planted-4363-*.patch, apply each one, and save the red log; then revert (reader R167, 2026-12-24: right; spec-handover/MG-4363-plants-run-2026-12-24/results.tsv:2-23, 22 patches, each red on a core.mg4363 mode)
- [X] T019 Converge: specs/4363-mg-4363-paid-answer-survives/converge.md, a table of each FR, SC and AC to file:line and test, or the gap (reader tick00, 2026-12-24: specs/4363-mg-4363-paid-answer-survives/converge.md)

## Dependencies

- T001 → T002 (red check). T003 → T004 → T005 block every story.
- US1 (T006-T009), US2 (T010-T011), US3 (T012-T013), US4 (T014) depend only on Phase 2. They touch the same files, so
  they run one after another in one slot: US1, US2, US3, US4.
- T015-T016 after the stories; T017-T019 last.

## Parallel Opportunities

- T013's amendment text and T016's reading can be done beside any code task (different files).

## Implementation Strategy

MVP: Phase 2 + US1 (the holder and the catch blocks) closes the gap MG-4205's FR-007 names. US2-US4 follow in the same
branch, and the build and tests come at the lead's wake-up.

## Phase 8: Convergence

- [X] T020 Add a test that song create, after the flow reached the plan step with a model plan, fails at a later step without --fallback (an existing --plan-out with --until generate): with --json `draft` in the result, without it the sentence naming the draft branch on standard error; plant: drop that sentence (tests/cli/studio/song/paid_answer_check.cpp, throw or a new mode) per FR-013 (partial) (reader tick00, 2026-12-24: tests/cli/studio/song/paid_answer_check.cpp:408-428; core.mg4363.answer_after_exception Passed)
- [X] T021 Add a test with a refused turn 0 and a turn 1 that fails after delivering text (a cut repair reply): `received` is turn 1, `received_earlier` holds turn 0, and without --json both blocks stand in turn order; plant: fill() without received_earlier (tests/cli/studio/song/paid_answer_check.cpp) per FR-002 and Edge Cases (partial) (reader tick00, 2026-12-24: tests/cli/studio/song/paid_answer_check.cpp:751-768; core.mg4363.* Passed)
- [X] T022 studio run and studio replay hand a line's unseen reply on in their own result with its line (studio_script.cpp, Executed::received); test throw-script with a registry that lifts the script's provider rule; spec FR-002 says that today the rule stops such lines first (reader AA 1) (reader tick00, 2026-12-24: src/cli/studio/studio_script.cpp:284-287; tests/cli/studio/song/paid_answer_check.cpp:371; core.mg4363.answer_after_exception Passed)
- [x] T023 Ignore SIGPIPE in the non-Windows mains of midigenesis_ws and the studio host; the plain help page checks its output; cli.mg4363.stdout_closed_pipe on Linux and macOS (reader AA 4) (ticked 2026-12-26 from the CI logs the outside closeout read of 2026-12-26 confirms: cli.mg4363.stdout_closed_pipe passed on Linux, CI run 51982555302 at 4e0c0779cf, and on macOS, run 51911835093 job 160507920783 at 9a38e41849; the MCP server part added by 7183f52635 is not yet seen in a Linux or macOS run)
- [X] T024 A plan the planner refused (turn 0 answered by a repair turn, or refused after it) is `usable: false` with the marker "refused, not usable"; spec, contract and test refused-create (reader AA 6) (reader tick00, 2026-12-24: src/cli/studio/studio_core.cpp:529; tests/cli/studio/song/paid_answer_check.cpp:733; core.mg4363.* Passed)
- [X] T025 A run file that fails beside a cut or prose reply is named and wins with exit 3 (FR-007); test out-prose (reader AA 7) (reader tick00, 2026-12-24: tests/cli/studio/song/paid_answer_check.cpp:620; core.mg4363.answer_after_out_failure Passed)
- [X] T026 docs/cli/README.md names what is shown after a reply arrived, the --out check, the failed run file and standard output, studio run's received and the refused rerun of a stored plan (reader AA, public page) (reader tick00, 2026-12-24: docs/cli/README.md:3683-3699, :5350-5356)
- [X] T027 The probe-file check in out-full; patches for executeRequest without its holder and each new plant in C:/GIT/MidiGenesis-tmp/spec-handover/ (reader AA 5) (reader tick00, 2026-12-24: tests/cli/studio/song/paid_answer_check.cpp:611-615; C:/GIT/MidiGenesis-tmp/spec-handover/planted-4363-executeRequest-no-holder.patch, planted-4363-probe-left.patch)
- [X] T028 A rerun over a refused plan whose refusal the flow record does not name is refused as uncertain (src/cli/studio/studio_song.cpp); the sweep of tests/cli/studio/song/paid_answer_check.cpp runs over a refused plan and prose too, per FR-010 (reader II 1) (reader tick00, 2026-12-24: src/cli/studio/studio_song.cpp:582; core.mg4363.answer_after_write_failure Passed)
- [X] T029 A refused plan is `usable: false` from the refusal on, also when the repair turn is not sent or nothing can be stored (llm_song_plan.cpp, studio_core.cpp, studio_song.cpp); modes repair-unsent and repair-served, per FR-002 (reader II 3) (reader tick00, 2026-12-24: tests/cli/studio/song/paid_answer_check.cpp:781, :800; core.mg4363.* Passed)
- [X] T030 Patches in C:/GIT/MidiGenesis-tmp/spec-handover/ for FR-002 (replaced-turn0-shown, refused-marked-late), FR-004 (reply-in-run-file), FR-010 (refusal-asked-again) and FR-012 (second-send) (reader II, CHK023) (reader tick00, 2026-12-24: C:/GIT/MidiGenesis-tmp/spec-handover/planted-4363-replaced-turn0-shown.patch, -refused-marked-late, -reply-in-run-file, -refusal-asked-again, -second-send)
- [X] T031 docs/cli/README.md: the refused plan whose refusal was not recorded, a refused plan that is never usable, a replaced turn 0; the old sentence of the lost text is gone, per FR-014 (reader II 2) (reader tick00, 2026-12-24: docs/cli/README.md:3689-3697)

## Gate 4c review (2026-12-25)

- T002 open: the red log C:/GIT/MidiGenesis-tmp/agent-alias-scratch/red-4363.log does not exist.
- T016 open: no record shows the registered experiments' mock scripts and goldens (e14, e15, e36, e42, e65) were read.
- T023 open: SIG_IGN is in src/cli_ws/main.cpp:58 and studio_core_host_main.cpp:66, but cli.mg4363.stdout_closed_pipe runs only on Linux and macOS; no Linux or macOS CI log is cited.
