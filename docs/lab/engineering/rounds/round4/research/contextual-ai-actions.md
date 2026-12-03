# MG-594 Contextual AI actions - research note

Sources (register: docs/lab/engineering/research/sources.json, docs/lab/engineering/research/source-register.md): S1060, S1061, S1062.

| Source | Claim used (paraphrase) | Decision | Test |
|---|---|---|---|
| S1060 Microsoft, Menus and context menus | Context menus belong to one element and carry its secondary commands; frequent commands also deserve a visible control. | The three AI verbs sit in the editors' context menus and in an "AI actions" toolbar with shortcuts. | `test_context_ai_actions` |
| S1061 Qt, QContextMenuEvent | The same event arrives for a right click and for the menu key (reason Keyboard). | One external event filter serves pointer and keyboard users; the editors' paint and input code is not edited. | `test_context_ai_actions` (keyboard-reason events) |
| S1062 HAX guidelines G1, G8, G9, G11 | Make capabilities clear; make dismissal and correction efficient; show why. | Read-only preview with exact counts and locked material named; results are candidates the person approves or rejects; disabled menu entries state the reason. | `core.contextual_actions` |

## Limitations

- Guidance sources, not studies of music editors; no user research was done (automation is not user research).
- The provider route is exercised only with a scripted mock seam labelled mock; no real model was contacted.
- Each action opens one guided session; panels that follow "the latest open session" may pick it (recorded for MG-596).
