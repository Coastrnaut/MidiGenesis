# MG-460 Task next action: research notes

Round 3 research note. New source S822 and reused sources S398 and S622 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md. S822 was read on 2026-12-01 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S822 | Microsoft, Guidelines for progress controls (Windows apps) | Types of progress; No progress indication necessary | A percentage (determinate) indicator is for operations whose duration is known. When completion time is unknown, use an indeterminate state. Text can show status for work that does not block the user. | A song session has no known duration: tasks are unequal and some wait for the person. The card therefore shows the next step as a sentence and the counts "N of M tasks done; K unfinished". It shows no percentage, bar or time estimate. | A determinate bar from done/total (rejected: it implies a predictable end). An estimated time (rejected: AutoCreator section 4). | `core.next_action` honesty check; `test_next_action_card`. |
| S398 / S622 | NN/g, Visibility of system status; Progress indicators | Status guidance | Show the actual state of the system and what it is doing. | The next action is derived only from durable records, with the person's steps marked "Your step". Every waiting task names the tasks it waits for and their states. | A generic "working..." label (rejected: says neither what nor why). | `core.next_action` readiness oracle. |

Limitations: automated checks only, not user research. The card is not yet placed in the Studio 2.0 shell (MG-466). It
starts nothing; each step is taken through its own control.
