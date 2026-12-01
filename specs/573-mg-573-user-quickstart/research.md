# Research: MG-573 User quickstart

No new external source (range S950..S959 unused). Content comes from the product's tested behaviour; prior research
already informs it (MG-394/MG-539 first-run and simple mode, MG-524 export assistant, MG-329 workbench bridge).

## Decision 1: proposal path

- Decision: composer workbench offline proposals (Generate proposals, Compare, Approve).
- Rationale: works offline with no consent or provider; approval is one undoable version (tests
  `test_composer_workbench`, `test_workbench_workspace`). Provider sessions are MG-575.
- Alternatives: the Variations panel (no menu fills it, per the tutorial); candidate panels of MG-497..506 (not hosted
  in the studio).

## Decision 2: screenshots

- Decision: only `native-*.png` captures from `.autonomy/evidence/MG-302/` (owner-host native batch) or
  `docs/round3/ux/screenshots/`; others pending.
- Rationale: acceptance says current native UI; the existing `window-*`/`dock-*` captures come from the offscreen
  inventory run and the classic layout.

## Decision 3: obsolete names

- Decision: OBSOLETE = a bold menu path absent from the current command map. Examples caught: "Transport > Play"
  (now Play/Pause).
