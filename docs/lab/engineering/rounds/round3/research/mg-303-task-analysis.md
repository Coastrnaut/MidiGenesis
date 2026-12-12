# MG-303 research note: task analysis

Source: S303. The full record is in [register/sources.jsonl](../../../../../../tools/repo_check/data/research/register/sources.jsonl) and the
[source register](../../../../../../tools/repo_check/data/research/source-register.md).

| Source | Section | Paraphrase | Design hypothesis | Alternative considered | Test |
|---|---|---|---|---|---|
| S303 Rosala, Nielsen Norman Group (2020), "Task Analysis: Support Users in Achieving Their Goals" | Stage 1: Gather Information; Stage 2: Analyze Tasks | Task analysis studies how users carry out tasks toward a goal. It is usually written up as a hierarchical breakdown into tasks and subtasks. "Plans" capture variation, for example novices taking more steps than experts. The finished diagram is then evaluated for step count, demands and time. | Per-journey flows with separate novice and experienced plans, tied to real inventory ids, will expose step counts and failure points before the Round 3 redesign. | Keystroke-level (GOMS) timing was rejected for now because it needs measured operator times. Step counts are recorded instead. | `ux.task_analysis` resolves every step to the MG-302 inventory and recomputes counts and target verdicts. `ux.task_analysis_negative` covers 12 defect classes. |

Limitation, which S303 itself warns about: an analyst simulating a task over the inventory is not the same as
observing real users. The step counts describe the UI as built. They are not measured user behaviour.
Usability measurement belongs to MG-314 and MG-552..557. There is no participant study in this project.
