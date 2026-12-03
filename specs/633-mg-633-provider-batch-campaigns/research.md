# Research: MG-633 Provider batch campaigns

Sources are the repository and the research lead's evidence; no new external sources (none in range assigned).

## R1 Stage table

- Decision: default stages S0 spec (Claude), S1 plan with hook (Claude), S1.5 lint (offline), S2 alternative hooks
  (Qwen), S3 compile (offline), S4 measure (offline), S5a first critique (Qwen), S5b final critique (Claude),
  S6 revise (offline), S7 select (Qwen judge), S8 export (offline). 11 stages: 3 Claude, 3 Qwen, 5 offline.
- Rationale: docs/lab/production-strategy.md section 2 (who does what), section 3 (stages, Claude calls per stage) and
  section 7 item 1 (S1+S2 merged, new S1.5 lint).
- Alternatives: the original S0-S8 without corrections (rejected: P0 showed the hook fixes the loop); a fixed table
  without per-campaign override (rejected: the table is data).

## R2 Where money and state live

- Decision: money only in the MG-485 ledger, one session budget per campaign (`campaign:<label>`), role budgets
  `claude` and `qwen`; state in the workspace event log (MG-593/MG-631 write-ahead pattern).
- Rationale: CLAUDE.md "reuse durable reservations"; the request journal (MG-339..341) is task/session-bound and its
  orchestration-session lifecycle does not fit a brief batch; the ledger already has `dispatched` and crash recovery.
- Alternatives: request journal intents linked to ledger attempts (rejected: needs MG-359 tasks per step and a
  session per brief, much larger change); a new campaign table (rejected: parallel store).

## R3 How the chain is told to use the campaign's reservation

- Decision: `PersistentBudgetProvider::adoptReservation` / `ProviderChain::adoptReservation` (MG-494). The campaign
  reserves with `reservationFor(request)` so the amount equals what the layer would reserve; it checks the
  reservation's session label and role equal the campaign budget and lane.
- Rationale: one reservation per request, charged once; dispatch mark committed before the inner send.

## R4 Never-dispatched reservations on resume

- Decision: release (failed_unsent, no charge) and resend once automatically; after generic recovery made it
  uncertain, hold it for the person (retry needs no acknowledgement since `dispatched` is false).
- Rationale: the ledger's `dispatched` flag is committed before any send, so a reserved attempt is provably unsent.
- Comparison with MG-341 (request journal) and MG-593 (planner write-ahead events):
  - Shared rules: a request is recorded before it can be sent; a request that may have reached the provider without a
    stored result is uncertain, listed for the person and never resent automatically; only the person resolves;
    retry of a billable possibly-sent request needs the duplicate-charge acknowledgement (MG-341 FR-007); opening,
    recovery and reading the view send nothing (MG-341 FR-005, MG-593 FR-012).
  - Intended difference 1: MG-593 treats every request event without a result as uncertain. The campaign separates
    never-sent from uncertain with the budget ledger's dispatched flag (the MG-341 never_sent vs unknown split), so a
    provably unsent request is not shown as a possible charge.
  - Intended difference 2: MG-341 offers a never-sent attempt to the person ("send" or "abandon", FR-008). The
    campaign's resume is itself an explicit request to continue the campaign (opening the workspace never starts it),
    so it releases a never-dispatched
    reservation without charge and sends that stage once as part of that resume; no charge can be duplicated because
    the request provably never left. If startup recovery already turned it uncertain, the campaign follows MG-341 and
    holds it for the person.

## R5 Interruption emulation

- Decision: a stop hook at three points plus a budget port wrapper that refuses `settle` (leaves `dispatched`).
- Rationale: matches existing fault-injection practice (provider_budget_check, resume_routing_scenario) without
  process kills; reopening = a new `BatchCampaign` and a new `WorkspaceService::open` over the same store.

## R6 Stage content

- Decision: the stage handler (request builder, guard check, offline step) is supplied by the caller; the campaign
  owns sequencing, money and durability only.
- Rationale: the prompt kit (MG-625) and the composer own prompts and checks; keeps this feature scoped.
- Limitation: wiring the real prompt-kit stages, compile and metrics to a handler is a follow-up.
