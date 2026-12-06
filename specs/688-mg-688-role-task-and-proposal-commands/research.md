# Research: MG-688
- Decision: proposals = existing draft-branch candidates staged by `song.propose`; records as workspace events. Rationale: reuses the studio's staging; no schema change. Alternative: a new proposals table (rejected: migration for no gain).
- Decision: accept = MG-654 promotion (`runMergeAction` promote) after an explicit `--base` head check. Rationale: three-way promotion with lock and conflict refusals, same as `branch promote`. Alternative: a direct commit of the candidate content (rejected: would overwrite later main changes and bypass conflict detection).
- Decision: tool loop in memory (MG-174) with the role's MG-361 client tools. Rationale: durable composer loops need a session task. Alternative: create a session per CLI run (rejected: new persistent state for a scripted call).
- Basis: Yang et al. 2024, arXiv:2405.15793 (agents act through explicit commands with feedback).
