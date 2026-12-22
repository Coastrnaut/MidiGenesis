# Contract: evaluate.gate branch target (MG-3848)

1. Input: either `{session_id, project_id[, candidate_id]}` (unchanged) or `{branch}` plus the existing options
   (`required_roles`, `exact_bars`, `enforce_ranges`). Both forms at once: `mcp.evaluate.target` ("give either branch or
   session_id and project_id"); neither: the same code.
2. `branch` without a bound song workspace: `mcp.song.unavailable` (the song tools' existing error); unknown branch: the
   workspace's unknown-branch error.
3. The gate runs `hardGate(branchScore, cfg)` with `cfg.lockReference = mainHeadScore` (none for `main`).
4. Answer: the existing fields; `revision` = branch head token; `lock_reference` = "main"; `branch`; `promoted` false;
   `promotion` text. A session-target answer has none of the three new fields.
5. Read-only: the song workspace has the same branch heads before and after the call.
6. Promotion stays with the person: an agent write to main is refused (`ws.service.not_permitted`), export of an
   unapproved candidate is refused (`mcp.song.not_approved`).
