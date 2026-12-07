# Second simulated referee wave (RP-180, 2026-12-05): historical record

**Status: historical.** This folder holds a closed review pass, kept as it was written. It is not a current requirement. The paper's current state is in [../../manuscript.md](../../manuscript.md), and the current evidence verdicts are in [../../evidence-register.json](../../evidence-register.json).

**What it is.** Five simulated, AI-assisted referees covered fields the first wave ([../review-wave1/](../review-wave1/README.md)) did not: computational creativity (`cc`), DAW and music production (`daw`), music copyright and licensing (`law`), programming languages and DSL design (`pl`), and research software engineering (`rse`). These are not independent human reviews.

| Files | Content |
|---|---|
| `BRIEF-*.md` | the briefs given to the referee, fact-audit, answer and verifier roles |
| `cc`, `daw`, `law`, `pl`, `rse` (`.md` and `.json`) | one report per field; the `.json` holds the objections in machine-readable form |
| `objections.md` | every objection of this wave and its disposition |
| `answers-H1.md` .. `answers-H6.md` | the answers, grouped H1-H6 |
| `fact-audit-A.json` .. `fact-audit-E.json`, `fact-fixes.md` | fact audits of the manuscript and the fixes made |
| `citation-health*.md`, `citation-health.json` | the citation-health check |
| `oa-calls.jsonl` | the scholarly-index lookups made during the wave |

**What superseded it.** Accepted objections were folded into the claim records (`../../evidence/literature/C##.json`, review round 16 in `../../evidence/literature/review-round16-*.json`) and into the manuscript.

**Why it stays here.** The pinned manuscript and gated feature specs cite files in this folder by path, so the folder is labelled as an archive in place and not moved.
