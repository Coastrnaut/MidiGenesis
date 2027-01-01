# Contract: status lines and role cells

- Song line (unchanged wording kept): "Session <status> (<provider mode>): <n> change(s) await your approval."
- Roles line, a separate sentence after it: "All roles finished." | "Not finished: <role> (<reason words>)[, ...]."
  Reason words: step_budget "skipped: the step budget ran out"; not_started "not started"; stopped "stopped before it finished"; answer_cut_off "answer cut off".
- A session with no roles: no roles line.
- AI song flow final status: "Step 5 of 5: generation finished; ..." then the roles line as its own sentence, then the existing "Staged per role" and not-run specialists sentences.
- Role cell: see data-model.md; also in the row's accessible text.
- Stored record task object: {"role": ..., "status": ..., "reason": ...} with "reason" present only when non-empty.
