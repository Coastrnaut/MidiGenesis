# Tasks: `budget show` lists spend on refused proposals (MG-1260)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/budget-show-refused.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read cmdRoleRun (src/mcp/studio/studio_roles.cpp), proposals accept and records (src/cli/studio/studio_proposals.cpp, src/cli/studio/studio_proposal_records.h) and budget show (src/cli/studio/studio_provider.cpp)

## Phase 2: Foundational

- [X] T002 Add `budgetSession` and `providerAttempts` to ProposalRecord and its JSON (src/cli/studio/studio_proposal_records.h, src/cli/studio/studio_proposals.cpp) and the event kind `studio.proposal.refused`

## Phase 3: User Story 2 - Charge a role run to a budget session (P1)

- [X] T003 [US2] In cmdRoleRun (src/mcp/studio/studio_roles.cpp) accept `--session LABEL` (params `session`, role run schema): missing session -> `studio.budget.no_session`, exit 9, nothing sent; wrap the provider in `ws::PersistentBudgetProvider` (DirectBudgetPort, binding session/role/provider class, zero prices for mock and replay models); collect attempt ids; record them and the session on each staged proposal
- [X] T004 [US2] Map `--session` for role run in src/cli/studio/studio_core.cpp if not already mapped (already mapped by addProviderOptions for every command; the role run schema gained `session`)

## Phase 4: User Story 1 - See what refused proposals cost (P1)

**Independent test**: `core.studio_budget_refused_proposals`

- [X] T005 [US1] Write tests/cli/studio/provider/refused_proposals_check.cpp: session, charged mock role run with usage 800/100, main moved, stale accept refused -> budget show lists 1 line with the run's tokens, total equals it, `usage` unchanged (fails before T006/T007); locked refusal carries its code; later accepted / rejected not listed; missing session exit 9; without --session no attempts (the mock script format gained an optional per-reply `usage` so the scripted replies report 800/100 tokens)
- [X] T006 [US1] Append a `studio.proposal.refused` event on `ws.service.stale` and `ws.merge.locked` in cmdProposalsAccept (not on dry run) in src/cli/studio/studio_proposals.cpp; state reader unchanged
- [X] T007 [US1] In budget show (src/cli/studio/studio_provider.cpp) add `refused_proposals` lines (`proposal`, `role`, `refusal`, `refusals`, `requests`, `input_tokens`, `output_tokens`, `cost_usd`, `unknown_cost_attempts`) and `refused_proposals_total` (each attempt counted once); update the output schema
- [X] T008 [US1] Register `core.studio_budget_refused_proposals` in tests/cli/studio/provider/provider.cmake

## Phase 5: Polish

- [ ] T009 Build Release; run `core.studio_budget_refused_proposals` and the provider, proposals, roles and catalog suites (build token, QUIET check)

## Dependencies

T002 -> T003 -> T005..T007; US2 before US1 (spend must exist before it can be listed).

## Implementation strategy

US2 then US1; both required for AC-1.
