# Research: MG-1589

- Decision: run the five roles through their existing analyse functions (`reviewHarmonyPlan`, `analysePercussion`,
  `analyseCounterpoint`, `analyseExpression`, `analyseGenre`) and log their findings.
  Rationale: the row asks that each role "act"; the reviews exist, are deterministic and offline, and need no request
  parameters. Alternatives: build proposals from each specialist's propose function (needs per-role request choices and
  windows; deferred, not required by the row).
- Decision: an `optIn` flag on the runnable table keeps the five out of `defaultSessionRoles()`.
  Rationale: FR-004 (no output change). Alternative: a separate list (duplicates the table).
- Decision: `coordinator` is accepted by `validateSessionConfig`, removed from the step order by `sessionRoleOrder`,
  and logged once at the first run step when the config lists it.
  Rationale: the coordinator is the sequencer; making it a step would double-count budgets.
- Decision: `lead_composer` in plan-text runs gets a brief with the plan's genre and the plan length in seconds.
  Rationale: the coordinator requires a brief for that role; the plan is the reviewed source of truth.
- Decision: the role choice model is Qt-free (`aiSongRoleChoices`), so the check can test it without a window.
