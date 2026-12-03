# MG-481 Visualization integration: research notes

Round 3 research note. One new source (S867) informs MG-481; it is recorded in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S867 | Qt Test Overview (Qt 6 documentation) | GUI Testing; Keyboard and Mouse Simulation; Offscreen Testing | Keyboard and mouse simulation, offscreen widget tests (documented as complete only on X11), data-driven tests. | Building every merged view offscreen over a reopened workspace file and reading their text shows whether they map the durable records. | Screenshot comparison (rejected); human walkthrough (owner-only, not automated). | `test_visualization_integration`, `core.visualization_integration` |

Decisions without an external source:

- "Restart" drops every in-memory object, reopens the workspace file in a new store and applies the existing restart
  rule; the killed-process matrix of MG-356 is not repeated.
- History is compared record by record (session, task and song-level role configuration records); the only allowed
  additions after reopening are the restart transitions and the session status record.
- Views of MG-467..471 were not merged on main at integration time: divergence note, not simulated.

Limitations:

- Automation over scripted and mock results only; it says nothing about usability or real model output.
