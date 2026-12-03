# MG-458 Milestone settings: research notes

Round 3 research note. Reused sources S310, S311 and S680 are registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md. Claims are paraphrased. No new source was added. The levels-of-automation paper by
Parasuraman, Sheridan and Wickens (2000) was found as a bibliographic record (Crossref, DOI 10.1109/3468.844354). Its
abstract was not readable in this pass, so nothing here relies on it.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S310 / S311 | Amershi et al. 2019, Guidelines for Human-AI Interaction; HAX toolkit entries | G1 (make clear what the system can do), G17 (provide global controls) | People should be able to see what an AI system can do and set its behaviour globally. | Each policy produces explicit sentences about what agents may and may not do and where they write. The applied version stores the same sentences, so what was agreed is on record. | A mode name with help text (rejected: it does not say where agents write and nothing is recorded). | `core.run_policy` statements; `test_run_policy_panel` statements before apply equal after reopen. |
| S680 | Horvitz 1999, Principles of Mixed-Initiative User Interfaces | Principles on user control and the cost of acting under uncertainty | Automated action should respect the user's current agreement about initiative. | A policy change applies to future tasks only. A task that started under the earlier rules keeps them, so its result is held when it began under guided. | Apply changes at once (rejected: the acceptance criterion forbids it). Block changes while tasks run (rejected: it takes control away from the person). | `core.run_policy` future tasks only. |

Limitations: automated checks only, not user research. The panel is a standalone widget. Shell placement belongs to
MG-466. The autonomous start that turns the stored limits into a running autonomous session belongs to MG-459.
