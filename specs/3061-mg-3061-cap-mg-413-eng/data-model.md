# Data model: MG-3061

- **Observation**: songBeforeEdit, songAfterEdit, songAfterUndo, songAfterRedo (JSON text); switchedTo (track id);
  activeAfterUndo, drawTrackAfterUndo, scopeHoldsSwitchedTo (bool), activeSignalsDuringUndo (count), activeAfterRedo.
- **Oracle rule**: pass ⇔ songAfterUndo == songBeforeEdit ∧ songAfterEdit ≠ songBeforeEdit ∧ activeAfterUndo ==
  switchedTo ∧ drawTrackAfterUndo == switchedTo ∧ scopeHoldsSwitchedTo ∧ activeSignalsDuringUndo == 0 ∧
  songAfterRedo == songAfterEdit ∧ activeAfterRedo == switchedTo.
