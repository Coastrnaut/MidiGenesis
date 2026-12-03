# MG-474 Task conflict view: research notes

Round 3 research note. One new source (S853) and one registered source (S812) inform MG-474; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S853 | GitHub Docs: About merge conflicts | Merge conflicts; Resolving merge conflicts | When competing changes touch the same lines the tool cannot choose; the merge is blocked until a person resolves each conflict. | Show each collision with its exact overlap; offer only compare, rebase and reject; never combine automatically. | Automatic merge (rejected: AutoCreator section 5); last-writer-wins (rejected). | `core.task_conflicts` (exactly three actions; conflict recorded, not merged); panel has no merge button |
| S812 | GitHub Docs: Reviewing proposed changes in a pull request | Reviewing changes | Proposed changes are compared before a decision. | Compare shows the exact differences and stores nothing. | Decide without comparing (rejected). | `core.task_conflicts` compare stores nothing |

Decisions without an external source:

- Scope overlaps: tasks independent in the stored graph whose regions share bars and whose track scopes share a track.
- Proposal overlap: stored footprints plus stable note ids removed or modified by the stored patches.
- Rebase is MG-365 against the head of the session's branch; reject is the session's own person-only mode decision.

Limitations:

- No real provider proposals were inspected; fixtures are scripted mocks, labelled as such.
- No screen-reader session or human walkthrough was performed.
