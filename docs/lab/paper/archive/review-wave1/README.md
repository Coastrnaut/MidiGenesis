# First simulated referee wave (RP-179, 2026-12-04): historical record

**Status: historical.** This folder holds a closed review pass, kept as it was written. It is not a current requirement. The paper's current state is in [../../manuscript.md](../../manuscript.md), and the current evidence verdicts are in [../../evidence-register.json](../../evidence-register.json).

**What it is.** Six simulated, AI-assisted referees, one per field: MIR (`mir`), LLM agents (`agents`), HCI and co-creativity (`hci`), evaluation statistics (`stats`), software systems (`systems`), and ethics, law and creative practice (`ethics`). These are not independent human reviews.

| Files | Content |
|---|---|
| `BRIEF-*.md` | the briefs given to the reviewer, answer and verifier roles |
| `agents`, `ethics`, `hci`, `mir`, `stats`, `systems` (`.md` and `.json`) | one report per field; the `.json` holds the objections |
| `objections.md` | all 63 objections and their dispositions |
| `answers-G1.md` .. `answers-G6.md` | the answers, grouped G1-G6 |
| `claim-strength.md` | grade decisions after the wave |
| `decisions.py` | the lead's recorded decision per objection id (a data table, kept as written) |
| `oa-calls.jsonl` | the scholarly-index lookups made during the wave |

**What superseded it.** Accepted objections were folded into the claim records (`../../evidence/literature/C##.json`, review round 15 in `../../evidence/literature/review-round15-*.json`) and into the manuscript. The second wave is in [../review-wave2/](../review-wave2/README.md).

**Why it stays here.** The pinned manuscript and gated feature specs cite files in this folder by path, so the folder is labelled as an archive in place and not moved.
