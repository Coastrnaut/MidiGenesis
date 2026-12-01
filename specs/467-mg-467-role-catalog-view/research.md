# Research: MG-467 Role catalog view

Sources S840, S841 (docs/research/sources.json); notes in docs/round3/research/mg-467-role-catalog-view.md.

## R1 What "runnable" means

- Decision: runnable = a durable-plan task kind maps to the role (`roleForTaskKind`, 8 roles) or the staged
  coordinator runs it (`coordinatorStage`, 9 roles); union 16 roles. Percussion, counterpoint, genre specialists and
  the coordinator profile are contract only today.
- Rationale: matches code that actually dispatches (S840: make clear what the system can do, including gaps).
- Alternatives: every role "available" (rejected: overstates capability); provider configured = runnable (rejected:
  offline algorithms also run roles).

## R2 Status derivation

- Decision: priority open > completed > skipped > available/contract only; open = queued, ready, running,
  waiting_approval, failed, interrupted, uncertain (and unknown words); completed = none open and >= 1 succeeded;
  skipped = all cancelled/skipped.
- Rationale: visibility of system status (S841) — failed or uncertain work needs a decision and must not read as done.
- Alternatives: separate "failed" status (rejected for this feature: acceptance names four states; the counts name it).

## R3 Sources of stored work

- Decision: MG-359 sessions via `loadSessionFrom` on one read snapshot; MG-330 composer record via `ws::latestDrafts`.
- Alternatives: coordinator in-memory state (rejected: not durable).

## R4 Non-colour cues and theme

- Decision: word + symbol + token colour (MG-312 `status*` tokens) — WCAG 1.4.1 (existing S427/S619).
