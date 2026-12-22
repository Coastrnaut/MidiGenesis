# Research: MG-3021

- **Decision**: own two small rules instead of calling `tr::applyBoundaryTransition` (MG-766). **Rationale**: MG-766
  runs inside the MGL compiler on one engine cell with a generator context; the preview works on any finished song and
  must keep each dimension apart (MG-766 mixes pitch and drum velocity in one step). The tension rule keeps MG-766's idea
  (approach the arrival root, hold to the boundary). **Alternative**: reuse MG-766 with a role filter (rejected: needs a
  generator Context and FormCue that a finished song does not have).
- **Decision**: texture = dynamics ramp plus a drum fill on empty eighths. **Rationale**: MG-249 names energy ramp and
  drum fill as texture devices; neither moves a pitch. **Alternative**: thinning (removing notes) (rejected for now:
  removing notes makes the "never lowers" check of the combined take ambiguous).
- **Decision**: audition copies keep notes at their song ticks (notes outside the window removed, notes crossing it
  clipped). **Rationale**: the tempo and meter maps stay valid without shifting; a player seeks to the window start
  given in the report. **Alternative**: shift to tick 0 (rejected: tempo and meter changes inside the song would need
  rewriting).
- **Decision**: locks: a locked track, a notes region lock over the window on a track, or a locked note leave those notes
  unchanged; a locked section or a section region lock over the window refuses the preview (`seam.locked`), as MG-3834
  does for its fill.
- **Held-out guard**: no seam metric is read; `governance.r6_boundary_transition_heldout` names only MG-766 files.
