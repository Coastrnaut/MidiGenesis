# Research: MG-1909

- **R1 Rename or document.** Decision: document. Rationale: the recorded report of 30 November and the readers of later
  reports use the name; a second name for one value would have to stay for ever. Rejected: a new name with the old one
  still accepted.
- **R2 What is counted.** `Cell::accepted` is raised once per refinement proposal the search keeps, so it is 0 for arms
  without refinement. `TurnRecord::accepted` is true when one plan answer passed its checks.
- **R3 Where.** `round2-comparative-tuning.md` is hand-written; no generator overwrites it.
