# Research: MG-4007

Read in the code, not run.

- **Decision**: the tool builds the whole song of a reference only for `all_voice` and `combined`. **Rationale**: `top` uses the lines alone, so its report
  can't change. **Alternatives considered**: always build it: rejected, the bytes of `top` would then rest on a second path.
- **Decision**: the built song is marked as given notes and has the stated grid, or 480. **Rationale**: the report keeps "stated" or "assumed" (MG-4009). A
  grid outside the limits is still refused by the core with its label, so the song is then built in 480 and never used.
- **Decision**: a mode in `BundleOptions`, default top. **Rationale**: every other caller keeps its file. `screenFeatures` was refused with every bundle
  until now, because it needs `all_voice`; with the mode it works.
- **Decision**: the window sets the mode only where it fills the references itself. **Rationale**: a caller that brings its own references also brings its
  own mode. **Alternatives considered**: remember the mode of the last run: rejected, the page shows the present choice.
- **Decision**: unknown words are refused by the field's own form, before the tool runs. **Rationale**: so do the other fields with a fixed list.
