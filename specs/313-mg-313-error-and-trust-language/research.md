# Research: MG-313 Error and trust language

## R1 Message structure (S396, S397, S380)
- Decision: four parts (what happened, what is safe, what is not saved, what to do) with 1-3 verb actions; plain language; no blame; preserve input.
- Rationale: messages should say that a problem occurred, why, and give a solution the user can perform (S397); describe the specific problem, offer next steps, do not blame, preserve input (S396); recognise, diagnose, recover (S380 heuristic 9).
- Alternatives: generic "An error occurred" (rejected by S396); error codes first (hidden behind details).

## R2 Placement (S397, S398)
- Decision: background and task problems in header status and task list (banner), modal dialogs only when blocking (consent, unsaved close).
- Rationale: status problems belong in status areas (S397); users need visible system status (S398).

## R3 Truthful state (S310, S327, AutoCreator sections 5-6)
- Decision: every claim tied to declared state; uncertain dispatch has its own label; costs are estimates or unknown; the software never claims to have listened.
- Rationale: make clear what the system did and how well (S310); generative output can overwhelm and be non-deterministic, so labels must not overstate (S327); commit protocol: do not claim saved before commit, uncertain dispatch is conservative, no hidden duplicate charges (AutoCreator 5).
- Alternatives: optimistic "Saved" on click (rejected: violates the commit protocol).
