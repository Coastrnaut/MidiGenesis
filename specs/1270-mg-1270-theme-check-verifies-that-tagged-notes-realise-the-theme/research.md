# Research: Theme check verifies that tagged notes realise the theme

- **What exists**: `longform.theme_recurrence` (MG-615) counts sections holding a tagged note; MG-617 reports the same tag
  evidence. Neither reads pitches, so re-pitched notes keep the figure at its old value.
- **How tags are made**: the plan compiler stores a theme as scale-step offsets from its first pitched note in the start
  key, tiles it over a section, cuts it at the section end, and with development on alters every second statement. The
  check reads the notes the same way.
- **Decision**: leave the metric alone and report a second figure. **Alternative**: a new version of the metric, rejected:
  it is part of the frozen baseline and of recorded scores.
- **Decision**: intervals as scale steps. **Alternative**: semitones, rejected: a theme moved by a scale step changes its
  semitones but is the same theme.
- **Decision**: flagged below a share of 0.5. **Alternatives**: 1.0 (would flag planned development), any statement (would
  miss sections that are mostly off). Documented constant, not calibrated.
- **Decision**: `studio analyze --all --json`, as for MG-1264.
