# MG-475 Agent result summaries: research notes

Round 3 research note. One new source (S854) and two registered sources (S744, S813) inform MG-475; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S854 | GitHub Docs: About pull request reviews | Review decision types; timeline | Reviews end in comment, approve or request changes; conversations stay in the timeline to track decisions. | Each output gets one outcome with the recorded reason; the artifact stays on record. | Model-written narrative (rejected: could invent reasons). | `core.result_summaries` outcome and reason oracle |
| S744 | Fowler, Event Sourcing | How it Works | State and views are derived from stored events. | The summary is a projection; artifacts stay authoritative and loadable. | Copy artifacts into the summary (rejected: second master). | `core.result_summaries` verifyArtifacts, counts unchanged |
| S813 | Turpin et al., NeurIPS 2023 | Abstract | Stated explanations can misrepresent why a model answered. | Result summaries quoted only under their heading and disclaimer. | Present as reasoning (rejected). | `core.result_summaries` heading order, no reasoning claims |

Decisions without an external source:

- Outcome precedence: the person's decision, then superseded, conflict, stale, task cancelled; otherwise waiting.
- Reasons are copied from records; "no reason recorded" otherwise.

Limitations:

- No real provider session was inspected; fixtures are scripted mocks, labelled as such.
- No screen-reader session or human walkthrough was performed.
