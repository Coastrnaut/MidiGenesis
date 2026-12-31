# Research: A paid AI answer has a place in a song that already holds AI notes

Read at 02ccc5a8ff, without a build. MG-4447 was read on its branch at 47935ef53d. Nothing was reproduced.

## R1. Where does the refusal come from?

`WorkspaceService::prepare` calls `checkAiChartNotes` (service.cpp:671, chart_project.cpp:266) for every change. Allowed are a person's approval, merge, undo, redo, restore, chart edit, and
manual or lock edit in an interactive program. An `agent_patch` is always refused when it changes an AI note, and so is `mgl_compile`, also by a person (MG-3573 FR-009).
`ws::saveCandidate` (workbench_bridge.cpp:59) stores every proposal as an `agent_patch` on a new draft. So a proposal over AI notes can't be stored, although the refusal says "propose it".

## R2. Who stores proposals, and who pays?

| Caller | Paid AI? | Here |
|---|---|---|
| composer_session.cpp:1250 (answer arrives) and :1123 (end of the run, next save) | yes: roles of a plan, session | gets the step |
| contextual_actions.cpp:819 (model) and :763 (offline) | yes after MG-4443 | gets the step |
| variant_jobs.cpp:676 | yes after MG-4443 (Vary); the variant panel | gets the step |
| revision_request.cpp:382, :453 and inline_correction.cpp:244 | no: no sender is connected in the studio (`setSender` has no caller) | as today |
| task_launch.cpp:125 | no caller in the studio or the command line | as today |
| durable_critique.cpp:602, parallel_roles.cpp:529 and :573, conflict_resolution.cpp:211, full_song_workflow.cpp:650 | no provider in the studio | as today |
| studio_part.cpp:60, studio_motif.cpp:76, studio_auto.cpp:853 | offline commands | as today |
| song_workspace_tools.cpp:144, authoring_tools.cpp:189, evolution and melody tools | the host's AI, not the studio's money | as today (lead, 2026-12-23: no exception for assistants) |
| workbench_bridge.cpp:171 (workbench preview) | offline | as today: it says "not saved" |

**Decision**: the step is an argument that only the three callers with paid answers give. **Alternatives**: free the rule for every new draft line (MG-4447 and the lead rejected it: "drafts
are free" lets any agent write over AI notes); a new kind of change (every reader of kinds would have to know it).

## R3. Which answers does a run lose today?

- Session: `keepAnswerNow` returns the refusal, the coordinator ends the run with `orch.coord.keep` (coordinator.cpp:920-935). The answer stays in the window until it is closed (MG-4399).
- Action with a model: `storeError` with nothing kept returns the error (contextual_actions.cpp:836). The answer is in no record.
- Vary: `finish` returns before the result row is written (variant_jobs.cpp:678). The row has a start and no result, so it reads "interrupted", and Continue with the person's
  acknowledgement sends it again (:593).

**Decision**: a refusal is an outcome (MG-4131's record), a store error stops. `ws::isRefusal` (autosave.cpp:38) can't draw that line here: it doesn't
know `ws.service.ai_notes_protected`, and it decides what autosave drops (MG-4259's place), so it isn't changed. Every code but `ws.store.*`, `ws.blob.*`, `ws.id.*` and `ws.service.read_only` counts as a refusal.

## R4. Why is song create refused and not repaired?

Its line `song-<hash>` belongs to the brief, not to a run, it is used again by `--resume`, and the caller is a command (`Actor::cli`). MG-4447 says that a script's line gets no mark. AC-1
allows the refusal before the send. **Alternative**: compile onto the line as the person's approval: it would call a command's result accepted without anybody having accepted it. Rejected.

## R5. What can be done with a plan that song create already bought?

`--plan-out` is written only behind generate (studio_song.cpp:991-995), although its help text says "after review". So today the text can't be had at all. With FR-009 the file can be used in another
song with `studio plan apply`, which sends nothing.

## R6. Exit code

`exitCodeFor` doesn't know `ws.service.ai_notes_protected`; it ends in the default, 3 (input or output). It is a refusal: 7, like `ws.service.locked`. Commands that meet it today
(`part`, `motif`, `auto revise`) change from 3 to 7; the tests that name the old number are looked for at the build.

## R7. Does Approve pass the rule?

Yes: `acceptStoredCandidate` and `DocumentBridge::approve` commit as the person's approval, which `checkAiChartNotes` allows. Not changed, but checked in the new tests.

## R8. The MGL editor's Apply

`commitPlan` (document.cpp:1050) stores `mgl_compile` by the person and is refused in such a song. The editor then says "preview again, then apply", which doesn't help. Nothing is paid. **Decision of the lead, 2026-12-23**: the person's Apply is an acceptance, and the song keeps the mark that its notes come from an AI.
