# Contract: plan approval (MG-4871)

## SongSessionPlanner::adoptAndStart (both overloads)
- Errors before any write: orch.llmplan.not_permitted, ws.service.read_only, orch.llmplan.unknown,
  orch.llmplan.not_proposed, orch.llmplan.adopted, orch.llmplan.accept_field, orch.plan.invalid_text.
- Any later error before the commit: nothing of the approval is stored, and the error is returned as is (ws.store.*,
  orch.session.*, orch.plan.*).
- Reading the approval back after the commit fails: orch.llmplan.stored_unread (the plan is approved and stored).
- Success: one commit. It returns a PlanAdoption (start, provenance, readied tasks), as today. No provider request.

## SongSessionPlanner::resumeApproved(attempt, sessions)
- It returns the PlanAdoption of an adopted attempt whose session has no run. It writes nothing.
- Errors: orch.llmplan.unknown, orch.llmplan.not_adopted, orch.llmplan.has_run (the event `plan.llm.run`, a started
  task, a stored attempt, a recorded tool turn, or a session that is no longer active), orch.session.*. The fifth mark, a resume record of the
  composer, is not looked at here; `planRunTrace` does.

## composer::planRunTrace(song, approved attempt)
- It reads only. `Ran`: a branch's composer record names the session in any state, unless it is marked `never_ran`, or the command line's record names
  it with the version it made. `Unclear`: no such record, but the approval lacks `runs_noted` (an earlier version), a branch `session/...` was made after the approval, or a record can't be read. `None`:
  neither. The studio asks it before it offers or starts a generation.

## SongSessionPlanner::noteRunStarted(attempt)
- It stores the event `plan.llm.run` once. The studio calls it when the run has started, and again when the run ends if the song could not
  store it at the start. The command line calls it before it makes the song from the plan, after its own record names the session.
- Errors: ws.service.read_only, orch.llmplan.unknown, orch.llmplan.not_adopted, ws.store.*.

## Studio texts (owner wording, drafts)
- Failed approval before the commit: "Not approved: %1 (%2). Nothing was stored or sent; the plan is kept, approve it again."
- Already approved (orch.llmplan.adopted): "This plan is already approved. Choose Start generation; nothing was sent."
- Stored but not read back (orch.llmplan.stored_unread): "The plan is approved and stored, but it could not be read back
  (%1). Choose Start generation; nothing was sent."
- Read-only song: "Not approved: the song is open read-only, so the approval can't be stored. Nothing was stored or sent;
  open the song from a folder you can write to."
- Approved, no run: "Step 4 of 5: the plan is approved, but its generation has not started. Choose Start generation; nothing is sent until then."
- Approved, but the run failed to start: "The plan is approved (session %1) but the generation did not start: %2 Choose Start generation to start it;
  nothing was sent."
- Approved, and the song doesn't say whether it was generated: "Step 4 of 5: the plan is approved. The song does not say whether its generation has
  already run. Look first whether the Session tab or the song already holds its changes. Start generation makes new ones; nothing is sent until then."
- The question before a run with a model then (title "Start generation", Yes and No, No is the default): "This plan's generation may already have run;
  the song does not say whether it has. Look first whether the Session tab or the song already holds its changes.", "A new
  generation asks the AI again. [That can cost money.]", "Start the generation all the same?" After No: "Not started: this plan's generation may
  already have run. Nothing was sent."
- The mark could not be stored, neither at the start nor at the end; added to the text of the run's end: "The song could not note that this plan's
  generation has run: %1. The studio tries again when you choose File > Compose with AI. If you close the studio before that, it may offer Start
  generation for this plan again; that would be a second run."
- The run was started, did not finish and can't be resumed: as the next text, but its first sentence is "the generation of this plan was started, but
  it did not finish."
- The run is over and can't be resumed: "Step 4 of 5: the generation of this plan has already run. [It can't be resumed: %1.] Its open changes, if
  there are any, are in the Session tab. To generate again, open Plan card, choose Advanced, copy the plan's text into the MGL plan panel, and
  choose Start from MGL plan in the Session tab." Pressed all the same: "Not started: " and the same sentences, then "Nothing was sent."
- Other reasons after "Not started: ", each ending with "Nothing was sent.": "there is no approved plan to start here"; "the song is open read-only,
  so the generation cannot be stored"; "the generation of this plan is already running"; "the approved plan could not be read" (also with its
  code); a reason of the chosen roles or of the plan's text.
- A run that already sent requests and can be resumed: "Not started: this plan's run was interrupted after it had sent requests. Choose
  Resume to go on with it; nothing was sent."
- Button for an approved plan without a run: "Start generation".
- "Start generation" refused for any other reason: "Not started: %1. Nothing was sent." The button is
  then hidden if the plan has a run.

## CLI
- `studio song` approval of an adopted attempt with no run starts it (resumeApproved), and its output says
  "the plan was already approved; starting its generation" (owner wording, draft).
- An adopted attempt whose generation has begun is refused with orch.llmplan.has_run, and the message names Plan card and Start from MGL plan
  (owner wording, draft).
- The song is made and the event `plan.llm.run` can't be stored: exit code 0, and the output field `plan_run_note` says "the song is made; the note that its
  plan's generation has run could not be stored (%1); run the same command with --resume to store the note: it makes nothing again and asks no
  provider" (owner wording, draft).
