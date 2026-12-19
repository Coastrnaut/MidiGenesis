# Data model: MG-2172

## Role tool entry (existing)
`{tool, class, optional[], source, availability}`. New critic entries:
- `evaluate.critique_support`: class read, source registry, availability workspace, optional none, song-bound.
- `mgl.grammar`: class analyze, source registry, availability both, optional `code`.

## Role dispatch section (new)
`role_dispatch = {schema: "mg.role.dispatch/1", dispatched: [role...], never_run: [{role, reason}...]}`
- `dispatched`: roles whose turn came, in run order, each once (the reviewer when the review step ran).
- `never_run`: every other built-in profile, in profile order.
- `reason` in `dispatcher | not_runnable | not_in_session | step_budget | cancelled | awaiting_approval | failed | not_started`,
  the first that applies in that order.
- Invariant: the union of both lists is exactly the 20 built-in profiles, each once.

## Completeness check
`roleDispatchProblems(json) -> [message]`: a missing role, a role named twice, an unknown role, an unknown reason or a
missing section each give one message naming the role; empty means complete.
