---
description: "Tasks for MG-4447: Write works in a song made from an AI chart"
---

# Tasks: Write works in a song made from an AI chart (MG-4447)

**Input**: `specs/4447-mg-4447-write-in-an-ai-song/` (spec.md, plan.md, research.md, data-model.md, contracts/own-run-line.md,
quickstart.md)

**Tests**: requested by the lead (red test first). Tests come before the code they prove.

**Builds**: through the build token, `-j 5`, only `--target mg_core_tests test_verb_reply_kept test_proof_e_gui`; tests
through the test token. Logs go to `C:/GIT/MidiGenesis-tmp/mg-4447/`, never into the repository.

## Phase 1: Setup

- [X] T001 Write a red run log outside the repository: build `mg_core_tests` and `test_verb_reply_kept` on the branch tip
  before any code change, so the new tests below fail for the stated reason (log in `C:/GIT/MidiGenesis-tmp/mg-4447/red.log`)

## Phase 2: Foundational (red tests of the rule)

- [X] T002 [US3] Add the MG-4447 core cases to `tests/mgl/chart_project_check.cpp` (`core.chart_project`), on the
  imported AI chart song:
  - (a) `createRunBranch` by the person, then an agent_patch with `ownRun` = the run, replacing every AI note: stored, and
    the main line hashes the same before and after;
  - (b) the same change again on that line (head moved): `ws.service.ai_notes_protected`;
  - (c) an agent_patch with `ownRun` on a draft made with `createBranch` (no mark): refused with the same code;
  - (d) `ownRun` naming another run on a marked line: refused;
  - (e) `createRunBranch` by `Actor::cli()`, by `Actor::agent(...)` and by a file import: `ws.service.not_permitted`, and
    no line is made;
  - (f) `ownRun` with kind manual_edit: `ws.service.own_run`;
  - (g) a script's manual_edit over AI notes on main: still `ws.service.ai_notes_protected`;
  - (h) the mark survives closing and reopening (memory store reopened through the service).
- [X] T003 [US1] Add `writeInAnAiSong_data` / `writeInAnAiSong` to `tests/gui/test_verb_reply_kept.cpp`, rows "Claude API"
  (helper `Api`) and "Claude Code" (helper `Cli`), on `Song s(true)` (the AI chart):
  - local brief, Write, Send;
  - outcome kept; exactly 1 request (provider calls or `programStarts()`);
  - the draft holds the reply's chart; main byte for byte unchanged (`dumpOf`);
  - then Discard: main unchanged;
  - a second run plus Apply: main is the reply's chart, one new main version.
- [X] T004 [US1] Add `writeAndRepairInAnAiSong_data` / `writeAndRepairInAnAiSong` to `tests/gui/test_verb_reply_kept.cpp`,
  both rows:
  - on the AI chart song, the industrial write with an error and then its repair (fixtures `proof_e/write_industrial_error.txt`,
    `proof_e/repair_industrial.txt`), the repair confirmed;
  - outcome kept; 2 requests; "Repair: repaired" in the result; main unchanged until Apply.
- [X] T005 [US2] Add `writeThatCannotBeStoredSendsNothing_data` / `writeThatCannotBeStoredSendsNothing` to
  `tests/gui/test_verb_reply_kept.cpp`, both rows:
  - (a) the snare locked on the AI chart song (`Song::lockSnare`): Write refused with the reason in the status, Send off,
    0 requests and 0 starts;
  - (b) the song made read-only after a good preview: Send sends nothing, says why, 0 requests (a lock added to main after
    the run started doesn't reach the run's line, see spec US2 3).
  - (c) the AI chart song made read-only (`MemoryWorkspaceStore::setReadOnly(true)`) before Write: Write refused with the
    reason, Send off, 0 requests and 0 starts.
- [X] T006 [US1] Change `draftOfWriteHoldsTheChartText` in `tests/gui/test_verb_reply_kept.cpp` back to the AI chart song
  (`Song s;`), as before gate 1, and keep one empty-song case (`emptySongWritesAsToday`: `Song s(false)`, 1 send, song on the
  draft).
- [X] T007 Commit the red tests. Build `mg_core_tests test_verb_reply_kept`, run `core.chart_project` and
  `test_verb_reply_kept`, and record outside the repository that the new cases fail: AI-notes refusal after the send, and the
  missing `createRunBranch` / `ownRun` (compile errors are the red state of the core cases).

## Phase 3: User Story 3 — the owner's rule holds everywhere else (the mark and the check)

- [X] T008 [US3] In `include/midigenesis/workspace/service.h`, add `std::optional<std::string> ownRun` to `ChangeRequest`
  ("kind agent_patch only; never stored") and `Result<BranchRecord> createRunBranch(std::string name, std::string_view from,
  std::string runId, const Actor& caller)`.
- [X] T009 [US3] In `src/workspace/service.cpp`:
  - `writeBranch` takes an optional run id and writes `"run"` in the `branch.created` payload;
  - `createRunBranch` refuses unless the caller is kind user, interactive and not a file import (`ws.service.not_permitted`),
    and unless the run id is "1..64 bytes without control characters" (`ws.service.own_run`);
  - `prepare` refuses `ownRun` with any kind but agent_patch (`ws.service.own_run`), and computes `ownRunsFirstSong` =
    the line is a draft, its `branch.created` payload `run` equals `ownRun`, and `head->id == *branch->forkedFrom`;
  - pass `ownRunsFirstSong` to the rule.
- [X] T010 [US3] In `src/workspace/chart_project.cpp` and `include/midigenesis/workspace/chart_project.h`, add the parameter
  `bool ownRunsFirstSong = false` to `checkAiChartNotes`. It gives way only for kind agent_patch with that flag true; the
  comment names MG-4447 and the owner's rule.
- [X] T011 [US3] Build `mg_core_tests`; run `core.chart_project` green; commit.

## Phase 4: User Story 1 — Write makes a song in a song made from an AI chart

- [X] T012 [US1] In `src/orchestration/sentence_song.cpp`:
  - `startRun` makes the line with `createRunBranch(run.branch, "main", run.id, person)`;
  - Write's store (the `imp` lambda in `sendWrite`) sets `req.ownRun = run.id`.
- [X] T013 [US1] Build `test_verb_reply_kept`; run `writeInAnAiSong`, `writeAndRepairInAnAiSong`,
  `draftOfWriteHoldsTheChartText` and `emptySongWritesAsToday` green; commit.

## Phase 5: User Story 2 — a Write that can't be stored sends nothing

- [X] T014 [US2] In `src/orchestration/sentence_song.cpp`, add `canStoreSong(service, run)`: it stages an empty score with
  `mgchart.writer` = the run's backend, as agent_patch by `agent:writer` with `ownRun` = the run, on `run.branch`, with
  `WorkspaceService::stage`, which writes nothing. Call it in `prepareWrite` after `refuseBefore`, and in `sendWrite` before
  `sendOnce`; a refusal returns the service's error unchanged.
- [X] T015 [US2] Build `test_verb_reply_kept`; run `writeThatCannotBeStoredSendsNothing` green; commit.

## Phase 6: Polish and cross-cutting

- [X] T016 Run the neighbours through the test token: `core.chart_project`, `test_verb_reply_kept`, `test_proof_e_gui`,
  `test_verb_api_route_follows_limits`, and the workspace core suite (`-R "^core\.(workspace|chart)"`). Logs in
  `C:/GIT/MidiGenesis-tmp/mg-4447/`.
- [X] T017 [P] Write the planted faults as patches in `C:/GIT/MidiGenesis-tmp/plants-4447/`:
  - `p1-main-free.patch`: the rule off on main (the service treats the main line as an own-run line, and the rule gives
    way for any kind when the flag is set), caught by T002 (g);
  - `p2-foreign-draft.patch`: the mark's run id not compared (any draft counts as the run's own), caught by T002 (c)/(d);
  - `p3-after-send.patch`: no `canStoreSong` before the send, caught by T005 (0 requests);

  Apply each alone, build, run the named tests, record that each fails, then revert. Results in
  `C:/GIT/MidiGenesis-tmp/plants-4447/results.md`.
- [X] T018 Merge main once (`git merge main`) and rerun T016's list.
- [X] T019 Write `specs/4447-mg-4447-write-in-an-ai-song/converge.md` (the `/speckit-converge` step): what ran, the result
  as one line per task, the plant results by name. Restore `.specify/feature.json` to main's content.

## Dependencies

- T001 → T002-T006 → T007 → T008-T011 (US3) → T012-T013 (US1) → T014-T015 (US2) → T016-T019.
- US1 needs US3's mark and check; US2 needs US1's `ownRun` store (the stand-in uses the same request).

## Parallel opportunities

- T002 (core test file) and T003-T006 (GUI test file) touch different files.
- T017's three patches are written in parallel but run one at a time (one slot build).

## Implementation strategy

MVP is US3 + US1: Write works in a song made from an AI chart, and the rule holds elsewhere. US2 then closes the paid
refusals before the send.

## Note after T018: repeat count on the Claude Code route

`writeInAnAiSong` and `writeAndRepairInAnAiSong` failed on the Claude Code route in about 1 run in 3. The cause: the
second send of a test was refused with `cli.usage.unknown` ("a reading is ... not after a send",
`src/ai/cli_send_guard.cpp`, `readingFresh`), because the instant fake CLI let the new reading fall into the same second
as the last start. The guard is unchanged (lead's ruling). Only the test helper `Cli` changed: its route clock runs one
second behind the wall clock, so a reading entered after a start is always newer than it. There is no wait, no retry
and no longer timeout. The failure message now names Send's code and the dialog's status.
After the fix, both cases on the Claude Code route passed 24 of 24 times in a row (one more planned run never started:
it timed out waiting for a test token).

