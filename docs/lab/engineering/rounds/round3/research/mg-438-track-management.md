# MG-438 Track management: research notes

This is a Round 3 research note. Its sources are registered in docs/lab/engineering/research/sources.json and in source-register.md. S571 is new, and S505 now also informs MG-438. Both were read live on 2026-11-30 as read-only page fetches, and the claims below are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S571 | Microsoft Learn, Dialog controls | "Provide a safe action", "The three dialog buttons", "Confirmation dialogs" | Use a dialog to confirm an action before it completes. Always offer a safe button, which Escape triggers. Label buttons with specific responses. A default button answers Enter. | A removal confirmation should name the track and what is lost, with a "Remove track" button and a safe default Cancel. | Undo only (rejected: the acceptance gate requires confirmation). Typing the name to confirm (rejected: disproportionate). | `core.track_ops` checkRemoval; `test_track_manager_panel` removalNeedsConfirmation |
| S505 | Nielsen Norman Group, Preventing User Errors | Confirmation and undo guidance | Ask for confirmation before destructive actions, and support undo. | Confirmation plus exact undo, rather than either one alone. | — | as above |

Decisions that need no external source:
- Colour ownership stays with the MG-409 layer model and the MG-410 contrast check.
- Stable identities come from the persisted `nextId` (MG-012).

Limitations:
- Both sources are guidance, not usability studies.
- No user evidence is claimed.
