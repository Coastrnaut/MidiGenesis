# Feature Specification: "Run offline" really runs

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4603 (lost work; decision 446, dialogue B; research R155). Choosing "run offline later" never runs:
src/orchestration/offline_fallback.cpp:170 only records an assignment; `launchAssignedTask` (src/orchestration/task_launch.cpp:52) has no
caller and the panel's `offlineChosen` signal (src/gui/offline_fallback_panel.cpp:189) is connected to nothing. Same root as the
MG-2518 converge gap. Acceptance: in the studio (offscreen), choosing run offline on a refused task runs the offline engine and stores
its candidate; after a kill and restart the task is neither lost nor run twice [planted: offlineChosen unconnected; in this spec the
planted fault is the new `offlineTaskChosen` signal left unconnected, SC-003].

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- `OfflineFallback::chooseOffline` (offline_fallback.cpp:156-186) moves the task to the offline profile (`ResumeRouter::switchProvider`)
  and closes its pauses as "continue offline". It runs nothing.
- The panel then says: "The %1 task now uses the offline provider (native algorithms). Nothing was sent; earlier candidates are kept.
  It runs offline the next time you run or resume the session." (offline_fallback_panel.cpp:182-184). No studio path runs or resumes
  an assigned task, so that promise is never kept.
- The panel is built in src/gui/studio_shell.cpp:1505; only `statusPosted` is connected (:1521).
- `launchAssignedTask` refuses tasks that are done, in progress, unresolved or not queued, stores the candidate, and fails the task
  when the work fails (include/midigenesis/orchestration/task_launch.h:50-57).
- The provider handoff dialog has the same shape ("each moved task uses the new provider when it next runs",
  src/gui/provider_handoff_dialog.cpp:230); that path is MG-2518's and is not changed here.

## Clarifications

### Session 2026-12-24

Lead decisions, reversible.

- Q: Run at once, or at a later "run session" step? → A: At once, right after the person's choice, because the studio has no later
  step. The offline engine sends nothing, so no consent or budget step is added.
- Q: What does the panel say? → A: The new sentence needs the owner's yes (UI text). Proposed, **WAITING FOR OWNER**: "The %1 task now
  uses the offline provider (native algorithms) and is running. Nothing was sent; earlier candidates are kept." and, when it is done,
  "The %1 task ran offline; its candidate is ready to review." Until the owner answers, the implementer keeps today's sentences and
  only drops the clause "It runs offline the next time you run or resume the session." if the owner says so; the run itself does not wait.
- Q: What if the process is killed during the offline run? → A: On reopen the task is not lost: it stays assigned to offline and the
  person can run it again (entry point per FR-004). It is never started again by itself. A task whose candidate was stored before the kill is done and
  is never run again (the launch step refuses done tasks).
- Q: What if the offline run fails? → A: The task is failed with the engine's code, as `launchAssignedTask` does; the panel shows the
  code; nothing is sent anywhere.
- Q: What work does the offline run do? → A: For the offline profile the launch step passes no provider to the work
  (task_launch.cpp:79-80), so the studio supplies the work: the task's role run by the native offline engine on the task's base
  snapshot, the same engine the studio's offline compose uses. It runs off the window thread, like the other studio jobs, and the
  window stays usable.
- Q: Does this change the handoff dialog (MG-2518)? → A: No; it is named as the same root and left to MG-2518.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Choosing offline runs the task (Priority: P1)

**Why this priority**: the person chose to keep working offline and today nothing happens.

**Independent Test**: the studio window offscreen with a workspace song, a session task refused by a scripted provider, and the
offline fallback panel.

**Acceptance Scenarios**:

1. **Given** a refused task offered in the panel, **When** the person chooses offline, **Then** the offline engine runs and the task's
   candidate is stored and listed for review.
2. **Given** the run, **When** the provider log is read, **Then** nothing was sent to any provider.
3. **Given** the process is killed after the choice and before the candidate is stored, **When** the song is reopened, **Then** the task
   is still there, assigned to offline and not done; nothing runs by itself; and when the person runs it again with one action, it runs
   and stores its candidate (FR-004).
4. **Given** the process is killed after the candidate is stored, **When** the song is reopened, **Then** the task is done with one
   candidate, and choosing again is refused as done.
5. **Given** the offline engine fails, **When** the run ends, **Then** the task is failed with its code and the panel shows it.

### Edge Cases

- An offer with only pauses and no task: nothing runs (today's "paused request is closed" text stays).
- The song opened read-only: the choice is refused as today; nothing runs.
- Two quick clicks: the second is refused (in progress or done), never a second run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After a successful offline choice with a task, the studio MUST run that task through the launch step with the offline
  engine and store its candidate.
- **FR-002**: The run MUST send nothing to any provider.
- **FR-003**: A task MUST never run twice: a done task is refused, a task in progress is refused, and nothing runs by itself on reopen.
- **FR-004**: A task interrupted by a kill MUST stay visible and not done on reopen, and MUST NOT be refused for good. The launch step
  moves the task to Running before the work runs (src/orchestration/task_launch.cpp:104-106). It refuses a Running task as in progress
  (:64-66) and any state but Queued or Ready (:69-70). Today the studio's reopen (src/gui/document.cpp:1619, `ws::recoverSession`)
  moves a Running task with no dispatch mark to Interrupted (src/workspace/startup_recovery.cpp:181-184,
  src/orchestration/tasks/task_lifecycle.cpp:139-142), but only for an Active or Paused session. From Interrupted, only the person's
  resume (src/orchestration/pause_resume.cpp:300-301) puts it back in the queue. So after the kill and a reopen, the task MUST reach a
  state the person can run from the studio with one explicit action (the offline choice again, or resume). It is never left Running or
  Interrupted with no way back, and it is never started by itself. Tasks T001 and T014 check the session states and add the missing
  step. If the panel no longer offers it, any new button or text for it waits for the owner's yes (as FR-006). (Reader T1R, 2026-12-24,
  after research R171/R172: a lost-work hole.)
- **FR-005**: A failed run MUST fail the task with the engine's code and show it.
- **FR-006**: Panel text changes MUST wait for the owner's yes (Clarifications); the proposed sentences are recorded there.
- **FR-007**: An offscreen studio test MUST cover FR-001..FR-005, with a kill-and-restart case.

## Success Criteria *(mandatory)*

- **SC-001**: In the test, 100% of offline choices with a task end with a stored candidate (today 0%).
- **SC-002**: 0 provider sends during the offline run; 0 second runs after a restart.
- **SC-003**: Each planted fault turns red exactly the test named for it and no other test:
  - the panel's new signal `offlineTaskChosen` (tasks T007) left unconnected to the runner, as `offlineChosen` is today (tasks T011,
    which removes the T009 connect): T003;
  - the FR-004 reopen step left out (tasks T014): the kill-and-restart test T004;
  - a provider passed to the work (a send): T003's provider counter;
  - a done task launched again: T005.
  Each CTest log is kept outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4603-<plant>.log).
- **SC-004**: After a kill during the run and a reopen, 100% of such tasks can be run again with one explicit action, and 0 run by
  themselves.

## Assumptions

- The offline engine is the existing native engine the offline profile resolves to; no new music logic.
- Nothing of MG-1171..1183 is touched (B10.5).
- No text goes to any AI, so nothing sent, resent or switched changes, and no AI reply is stored.
