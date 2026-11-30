# Data model: MG-303 task analysis document

- **Journey section**: heading `## J<n> <name>` (n=1..6, names: First song, Edit, Revise, Pause and resume, Recover, Export), containing in order: `**Goal:**`, `**Preconditions:**`, one ```` ```mermaid ```` flowchart, `### Novice plan` table, `### Experienced plan` table, `### Failure points` table.
- **Step table** columns: `Step | Action | References | Method | Primary`. Step id `N<k>` (novice) or `E<k>` (experienced), k consecutive from 1. References: one or more backticked inventory ids. Method in {menu, button, shortcut, typing, dialog, selection, view}. Primary in {yes, no}.
- **Failure table** columns: `Id | Reference | Failure | Who | Current recovery | Addressed by`. Id `F<k>` consecutive; Who in {novice, experienced, both}; Addressed by: one or more `MG-NNN` in 302..581.
- **Diagram**: every N/E/F id of the journey appears as a node id exactly; no other N/E/F ids; context nodes `C<k>`.
- **Summary table** (`## Summary`): `Journey | Novice steps | Experienced steps | Novice primary | Experienced primary | Failure points`.
- **Targets table** (`## Round 3 targets`): `Target | Journey | Limit | Baseline (experienced primary) | Verdict`; verdict is `not possible today` when the journey says `**Completable today:** no`, else `met` if baseline <= limit, else `not met`. Every journey states `**Completable today:** yes|no`.
