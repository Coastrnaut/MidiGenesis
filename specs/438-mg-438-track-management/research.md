# Research: MG-438 Track management

## R1 Confirmation dialog for removal (S571, S505)

- **Decision**: A modal confirmation names the track and what will be lost. It has a specific action button ("Remove
  track") and a safe "Cancel" button. Cancel is the default and Escape cancels. The core refuses a removal without a
  matching confirmation, so the GUI cannot skip the dialog by accident.
- **Rationale**: Microsoft's dialog guidance (S571) says to:
  - use a dialog to request confirmation before an action;
  - always include a safe, nondestructive button that Escape triggers;
  - use button text that responds specifically to the question.

  Nielsen Norman Group (S505) recommends confirmation before destructive actions and support for undo.
- **Alternatives**:
  - Undo only, with no confirmation (rejected: the acceptance gate requires confirmation).
  - Typing the track name (rejected: disproportionate for an undoable action).

## R2 Colour ownership

- **Decision**: Colours stay in the MG-409 track layer model and are checked with MG-410 `checkCustomColor`.
- **Alternatives**: A song field (rejected: it would be a second owner of colour, and song undo would change view
  preferences).

## R3 Groups

- **Decision**: A flat label per track (`Track::group`), serialized only when set.
- **Alternatives**:
  - Nested group objects (deferred: routing and folding are non-goals).
  - Metadata JSON (rejected: hidden schema).
