# Research notes: MG-395 Professional mode

Sources: S676, S677 (docs/lab/engineering/research/sources.json); S383 (QMainWindow layouts by object name). Paraphrased; design
inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S676 Qt QDockWidget | Docks can be docked, floated, closed and toggled by an action | Keeping every panel as the same dock and changing only visibility per workspace and level keeps every function reachable | Rebuilding panels per workspace | `test_professional_mode` (every panel via View > Panels at both levels) |
| S677 NN/g, Customization vs personalization | Customization gives control but costs effort; many users never customise, so it must build on a good default | Complete default layouts per workspace and level, optional saved arrangement, reset | Empty layout; one fixed layout | Save, round trip, restart, reset |

Design notes (project decisions):

- Level switch = view state (MG-392): never creates, reloads or copies the song; panels are views over the document.
- The merged arrangement panels (track manager, section inspector, harmony, motif, energy) and the roll's velocity and
  expression lanes are hosted in the Studio 2.0 shell only; the classic window is unchanged.
- Saved layouts are per-user, versioned (392) window states keyed by workspace and level; a mismatching version is
  ignored and the default applies.

## Limits

- Automated checks only; no user study; layout usefulness is not measured.
