# Research: MG-3558

**Where the rule stands.** Decision: use `orch::lockViolations` as it is. Rationale: the workspace, the MCP compile tool and the agent paths use it; a second rule would drift. Alternatives: checks in each command (that is how the gaps arose); moving the rule into the core library (a larger move, no gain).

**Where the check stands.** Decision: at the saving place of each command, not inside the change itself. Rationale: the plan library must not depend on the orchestration library, and a check at the end also catches changes nobody thought of. Alternative: inside `applyTransaction` (wrong direction of the dependency).

**beat-feel keeps, the others refuse.** The lead's rule of 2026-12-13: keep what can be kept while the command still does its job.

**Note numbers in `compile --base`.** The comparison includes the number of a note. Decision: equal notes in locked bars keep the base number. Alternative 1: leave numbers out of the comparison; rejected, since it would weaken the rule for everybody. Alternative 2: copy the base notes into locked bars; rejected by the lead, the command refuses.

**What the rule does not compare.** Tempo, metre, key, and settings of a whole track. Written in the spec under Limits.
