# MG-368 Collaborative mode: research notes

Round 3 research note for collaborative mode. One new source (S682) and one registered source (S681) inform MG-368;
both are recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S682 | GitHub Docs, About protected branches | "Require pull request reviews before merging"; "Restrict who can push to matching branches" | A protected branch can require approving reviews before a merge and restrict who may push; a reviewer's request for changes blocks the merge. | Main is a protected branch: agents write only the session's draft, and the merge into main needs the person's approval of every milestone and an explicit merge. | Merging automatically after the last milestone (rejected: the merge is its own decision). | `test_collaborative_mode` merge refusals; `core.collaborative_mode` main-token invariant |
| S681 | Parasuraman, Sheridan and Wickens (2000), bibliographic record only | Model overview | Decision selection and action implementation can be automated separately. | Collaborative mode automates implementation on an isolated draft (safe staging) but not the canonical decisions (milestones, held candidates, merge). | One automation switch (rejected). | `test_collaborative_mode` staging and holds |

Decisions without an external source:

- "Safe" means the candidate's base is the current draft head and the workspace's own commit checks pass (locks,
  validation, agents never on main); anything else is held for the person. Automatic rebase stays with MG-365.
- Milestones are append-only `collab.milestones` events, newest version counts, redefinition only before work starts.

Limitations:

- The tests are automated; they are not a user study. Milestone and merge dialogs are later GUI features.
