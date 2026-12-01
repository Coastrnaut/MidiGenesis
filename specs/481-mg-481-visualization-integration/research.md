# Research: MG-481 Visualization integration

## How the GUI is exercised

- Decision: Qt Test offscreen panels over a real SQLite workspace file, keyboard where an action is taken, text read
  through the panels' accessible text; no screenshots claimed as user evidence.
- Rationale: S867 (Qt Test overview: keyboard and mouse simulation, offscreen platform, data-driven tests). Its note
  that offscreen is fully supported only on X11 is a limitation: the project already runs its Windows GUI tests
  offscreen; this is automation, not a usability study.

## What counts as a restart

- Decision: drop every in-memory object, reopen the file with a new store instance, apply the existing restart rule.
- Rationale: the killed-process matrix exists (MG-356); this gate checks the views over reopened durable state.

## Unmerged views

- Decision: MG-467..471 recorded as a divergence note (not merged on main at integration time).
