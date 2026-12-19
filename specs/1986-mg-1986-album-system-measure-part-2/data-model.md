# Data model: MG-1986

- **TransitionDevice**: `device` (thinning | sweep | ramp), `evaluated` (bool), `present` (bool), `reason`
  ("" | no_window_before), `evidence` (text and numbers: thinning tracks before/after and onsets before/after; sweep
  track, direction up|down, notes, beats; ramp kind velocity|density and per-beat values). Evidence is written for an evaluated thinning result (present or not) and for a present
  sweep or ramp; a device that is not evaluated carries only `evaluated: false` and its reason.
- **BoundaryTransitions**: `index` (0-based, section starts after the first), `bar` (1-based start bar of the section
  after), `from` and `to` section labels, `devices` (always three, in the order thinning, sweep, ramp).
- **TransitionReport**: `boundaries`, schema `mg.transitions/1`, plus the fixed note "presence, not quality".
- **AlbumTransitionReport**: `tracks` (track id, report) in album order, schema `mg.album_transitions/1`.
