# MG-367 Guided mode: research notes

Round 3 research note for guided mode. Two new sources (S680, S681) inform MG-367; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md and listed in the research review inventory.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S680 | Horvitz, Principles of Mixed-Initiative User Interfaces (CHI 1999) | Critical factors 7 and 9 | Poor guesses by automation should be cheap to reject, and users often want to complete or refine what an agent produced. | Approve / reject / revise per patch, with nothing written on reject or revise, keeps a poor guess at the cost of one decision and keeps refinement open. | Auto-apply with undo (rejected: the canonical version changes before the decision). | `unit.guided_mode` three-candidate scenario; `core.guided_mode` |
| S681 | Parasuraman, Sheridan and Wickens, A model for types and levels of human interaction with automation (IEEE SMC-A, 2000), bibliographic record only | Model overview | Acquisition, analysis, decision selection and action implementation can each be automated to a different level. | Guided mode automates candidate generation but keeps decision selection and implementation (the canonical write) with the person. | One global automation switch (rejected). | `unit.guided_mode` actor refusals |

Decisions without an external source:

- A plan approval names the SHA-256 of the canonical plan JSON, so it cannot silently cover a different plan (same rule
  as MG-338 decisions naming the version they produced).
- Decisions are stored as MG-338 decision records plus one `mode.decision` event per decision (subject = session);
  no migration.

Limitations:

- S681 was verified only as a bibliographic record; no level definitions from the paper are relied on.
- The tests are automated; they are not a user study. GUI approval dialogs are later features.
