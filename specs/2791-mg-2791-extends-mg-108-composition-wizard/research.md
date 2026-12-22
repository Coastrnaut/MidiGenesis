# Research: what the sliders should change

- Decision: Complexity moves section energy. Rationale: energy already drives the engines' density parameter, the parts that
  enter (minimum energy per role), velocity scaling and theme sections, so one number changes how busy the song is.
  Alternatives: a per-engine density parameter (only some engines declare one; it would flatten the energy curve).
- Decision: Creativity uses existing opt-in options. Low: `shareLabelMaterial` and `reuseTheme` (restating). High: lead
  `chord_snap` 0 (the lead may leave chord tones). Rationale: no engine has a general "variation" parameter; these options
  exist, are tested and change the song in a way a musician hears. Alternatives: changing the seed (random, not a direction).
- Decision: the middle third of Creativity changes nothing. Rationale: both options are on or off; the defaults must stay.
- Decision: the model path is unchanged. Rationale: its prompt carries the musician's words; changing the outbound text
  would need a new consent review.
