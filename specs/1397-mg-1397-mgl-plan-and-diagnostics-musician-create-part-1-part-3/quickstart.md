# Quickstart: MG-1397

1. Build `mg_studio_tests` (agent-ninja-release).
2. `ctest --preset agent-ninja-release -R "^gui\.mgl_editor\.apply_fix_and_undo$"` passes (offscreen).
3. By hand: open the studio, MGL editor, type `ENGINE bass_octav`, Check, select the error row, press Apply fix: the word
   becomes `bass_octave` and the error disappears; Ctrl+Z restores the typo.
