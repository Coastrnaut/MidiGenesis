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
- Errors: orch.llmplan.unknown, orch.llmplan.not_adopted, orch.llmplan.has_run (the session has a started task or a
  stored attempt), orch.session.*.

## Studio texts (owner wording, drafts)
- Failed approval before the commit: "Not approved: %1 (%2). Nothing was stored or sent; the plan is kept, approve it again."
- Already approved (orch.llmplan.adopted): "This plan is already approved. Choose Start generation; nothing was sent."
- Stored but not read back (orch.llmplan.stored_unread): "The plan is approved and stored, but it could not be read back
  (%1). Choose Start generation; nothing was sent."
- Read-only song: "Not approved: the song is open read-only, so the approval can't be stored. Nothing was stored or sent;
  open the song from a folder you can write to."
- A run that already sent requests: "Not started: this plan's run was interrupted after it had sent requests. Choose
  Resume to go on with it; nothing was sent."
- Button for an approved plan without a run: "Start generation".
- "Start generation" refused (for example, a run started meanwhile): "Not started: %1. Nothing was sent." The button is
  then hidden if the plan has a run.

## CLI
- `studio song` approval of an adopted attempt with no run starts it (resumeApproved), and its output says
  "the plan was already approved; starting its generation" (owner wording, draft).
