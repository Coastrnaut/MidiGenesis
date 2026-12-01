# Research notes: MG-431 Piano roll integration gate

No new sources: the gate integrates the decisions of MG-407..MG-430 (sources S500..S505, S560..S569, S610..S619,
S660..S669) and the MG-327 document bridge.

Gate design (project decisions):

- Real workspace files in a temporary directory, not a mock store, so "exact revision history" is checked on the
  durable path: one version per committed gesture, none for refusals, undo appends a version, reopening reproduces the
  token and the song bytes.
- The keyboard-only script uses the shipped shortcuts (Ctrl+Right cursor and selection, Up nudge, Right move,
  Alt+Shift+Right resize, = velocity, Ctrl+C and Ctrl+V, Ctrl+Enter create, Delete).
- Lock paths: mouse drag, nudge, delete, velocity, paste into a locked track, multi-track bulk edit, workspace approval
  (refused as ws.service.locked) and locked notes on an editable track.
- Native evidence: the gate's `nativeCapture` slot run on the Windows platform plugin saved
  .autonomy/evidence/MG-431/native-roll.png (an actual grab of keyboard strip and roll: drum lanes, loop band,
  playhead, proposal overlay, 7 tracks around bar 80 where the meter changes).

## Limits

- No person looked at or used the roll: the interactive native visual and interaction smoke is owner-pending.
- The session this ran in is a remote desktop session; the capture shows the software (raster) path.
