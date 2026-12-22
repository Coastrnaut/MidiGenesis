# Research: MG-3061

- **Decision**: test in the MG-413 focus test file. **Rationale**: its `Rig` already builds the four-track fixture with
  B active and D hidden; a new test program would repeat it. **Alternative**: a new test file (rejected: no new
  coverage, one more test name to list).
- **Decision**: the oracle judges recorded observations, not live objects. **Rationale**: the planted runs then need
  no product fault switch; they are the real observation with one fact changed. **Alternative**: a fault flag in
  LayeredRollEditor (rejected: product code for a test).
- **Code read**: `LayeredRollEditor::refresh` → `TrackLayerModel::reconcile(song)` keeps settings of known ids, so
  the active id survives Undo; `setActiveTrack` is reached only from the view's Alt+Up/Down signal, the shell's track
  list and view history.
