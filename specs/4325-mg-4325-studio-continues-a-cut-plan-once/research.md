# Research: MG-4325

## R1 Reserve both before the first send
- Decision: check both worst cases with the chain's plan precheck before the first send; the continuation is reserved again before its own send by MG-1128's callback.
- Rationale: the budget ledger has no hold for a later request (`BudgetedProvider::precheckPlan` reads totals, `src/ai/keys/budget.cpp:487-489`). The flow is busy for the whole
  attempt (`isBusy`, `ai_song_flow.cpp:61`), so nothing else in this flow spends in between; another studio action could. Then the continuation's own reservation refuses it
  before any send (MG-1128 AC), which is what AC-3 requires.
- Alternatives: a new hold in the budget ledger (new stored state, wider change); left for MG-4068 if it adds one.

## R2 Status of a continuation
- Decision: the GUI reads `ask_->continuation` after `receive`; no new planner status.
- Rationale: MG-1128 sets it before handing the continuation out (`llm_song_plan.cpp:910-913`). A new status would change a passed planner contract.

## R3 Compose route
- Decision: stop, name the cut; no continuation.
- Rationale: `PlanProvider::complete(system, user)` has no conversation turns (`include/midigenesis/ai/ai.h:66`); today a cut answer is sent again with "rejected"
  (`ai.cpp:333-340`) and cut again at the same limit, paying twice.
- Alternatives: a continuation on this route needs a turn-based provider interface; its own id if wanted.

## R4 Where the person raises the limit
- Decision: name "Max tokens" in the AI settings (`src/gui/panels.cpp:684`, "Maximum output tokens per request"), the value the plan request uses
  (`ai_connection.cpp:430`).

## R5 Where the cut part is kept while the question is open
- Decision: "Kept AI plans" (`PlanAnswers::receive`, `src/gui/kept_plans.h`).
- Rationale: it writes the file before it returns, tells when it could not, lists after a restart and lets the person read, save or use the text.
- Alternatives: the refused plan of the attempt (written only when the attempt ends, so not while the question is open); a new pending state in the song (a new record).
