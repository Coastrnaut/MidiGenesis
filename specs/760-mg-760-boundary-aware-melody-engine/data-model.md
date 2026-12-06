# Data model: MG-760

- EngineMode: `default` | `boundary-aware` (CompileOptions::engineMode; reproduce JSON `engine_mode`).
- FormCue (MG-673, read only): sectionIndex, sectionCount, tension, cadences [{start, end, type, root, targets}].
- Closing set: pitch classes; from the cadence cue with end == cell end, else {key tonic}.
- Held-out list: header path plus function names, in heldout_check.cmake.
