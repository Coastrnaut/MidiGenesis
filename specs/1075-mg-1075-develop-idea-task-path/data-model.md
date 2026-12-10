# Data model: Develop-idea task path (MG-1075)

## HookBars (Qt-free)
- `startBar`, `endBar` ([start, end), whole bars, 0-based); `sourceTracks` (ids used). Empty song -> refusal
  `shell.develop.no_hook`.

## DevelopProposal (panel state)
- `id` (ProposalSet id), `baseToken`, `state` (pending | accepted | rejected | out_of_date), `addedTracks` (ids),
  `scopeText` (lines of R4), `seed`.
- Transitions: pending -> accepted (Accept, base equal) | rejected (Reject) | out_of_date (Accept with moved base).
  accepted -> (Undo) song restored; proposal stays accepted in history, panel shows "Undone".

## AcceptDecision (Qt-free)
- `acceptDecision(baseToken, currentToken)` -> ok | stale with message text (R5).

## Task log `midigenesis.develop_idea_task/1`
- steps[{id, interactions, elapsed_ms, outcome, detail}], interactions, pointer_events (0), outbound_connections (0),
  completed, friction[], hook {file, sha256, notes, equal_after_accept, equal_after_undo}, stale {refused, song_unchanged,
  message}, human {task_time, scope_clarity, friction} = "not evaluated".
