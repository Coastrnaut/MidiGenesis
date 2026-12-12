# Implementation Plan: `budget show` lists spend on refused proposals

**Branch**: `feat/mg-1258-1280-plan` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1260-mg-1260-budget-show-lists-spend-on-refused-proposals/spec.md`

## Summary

1. `studio role run --session LABEL` (opt-in): the session must exist (`studio.budget.no_session`, exit 9, nothing
   sent); the role's provider is wrapped in the existing `ws::PersistentBudgetProvider` (direct ledger port, binding
   session/role/provider class, zero prices for mock and replay models), so every call of the tool loop is reserved,
   dispatched and settled in the session ledger with the mock's reported tokens and 0 USD. The proposal record gains
   `budget_session` and `provider_attempts` (attempt ids of the run). Without `--session` nothing changes.
2. `studio proposals accept`: when it refuses with `ws.service.stale` or `ws.merge.locked`, it appends a
   `studio.proposal.refused` event (proposal id, refusal code, time). Proposal state is unchanged (the state reader
   ignores this kind).
3. `studio budget show [--session LABEL]`: each session lists `refused_proposals` (one line per proposal whose latest
   decision is a refusal and that was charged to this session: id, role, refusal code, attempts, input/output tokens,
   cost USD, cost known) and `refused_proposals_total` (tokens and cost). `usage` is unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_studio_cli / studio command library (Qt-free), workspace ProviderBudgetLedger and
PersistentBudgetProvider, proposal records

**Storage**: song workspace: provider attempt records (ledger), song events (`studio.proposal.*`)

**Testing**: new core test `core.studio_budget_refused_proposals` (mock provider with usage); regression of the
provider/budget, roles and proposals suites

**Target Platform**: Windows x64 (of record), Linux/macOS development

**Project Type**: CLI commands of the studio family

**Performance Goals**: budget show reads the song's proposal events once per call

**Constraints**: Qt-free, offline, mock and replay providers only for role runs, no change without `--session`

**Scale/Scope**: studio_roles.cpp (flag, wrapping, record fields), studio_proposals.cpp + studio_proposal_records.h
(refusal event, record fields), studio_provider.cpp (budget show lines), studio_core.cpp option mapping (`session` for
role run if not mapped), 1 test

## Constitution Check

- Offline default, no unauthorized spending: PASS (role runs stay mock/replay; ledger records 0 USD; opt-in session).
- Reserve budget durably before requests: PASS (PersistentBudgetProvider reserves and marks dispatched before sending).
- No resend, no silent switch: PASS (the loop is run once; a budget refusal stops it and is reported).
- Transactional changes / stale refusal: PASS (accept refusal behaviour unchanged; only an audit event added).
- Qt-free core: PASS.
- Test-first: PASS (planted: refused proposal's cost must be a line, not only in the total).

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1260-mg-1260-budget-show-lists-spend-on-refused-proposals/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/budget-show-refused.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mcp/studio/studio_roles.cpp           # --session: ledger-charged provider, attempts on proposal record
src/cli/studio/studio_proposal_records.h  # refused event kind, record fields
src/cli/studio/studio_proposals.cpp       # refusal event on stale/locked; fields in record json
src/cli/studio/studio_provider.cpp        # budget show: refused_proposals lines and total
tests/cli/studio/provider/refused_proposals_check.cpp   # core.studio_budget_refused_proposals
tests/cli/studio/provider/provider.cmake  # registration
```

**Structure Decision**: reuse the ledger decorator and proposal event stream; no new storage table.

## Complexity Tracking

None.
