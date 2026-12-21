# Research: MG-2582

- **Decision**: reshape the engine's fresh notes instead of adding parameters to each engine. **Rationale**: more than 250 engines keep their output; one step and one measure serve all. **Alternatives**: search over seeds for a fitting result (slow, no guarantee); MG-1496 controls alone (they only leave notes out).
- **Decision**: denser halves the longest gap between onsets on the sixteenth grid and repeats the event there; sparser leaves out the weakest metric positions. **Rationale**: deterministic, keeps strong beats, works for drums.
- **Decision**: contour moves the top note of each event to the nearest pitch of the sounding chord (when the engine used a chord tone) or of the scale. **Rationale**: the harmony of the region stays. **Alternatives**: octave shifts only (too coarse within one octave).
- **Decision**: the steering is stored in the variant job, not only given to the generator. **Rationale**: an interrupted job continued later must use the same choices.
- **Decision**: a new append operation on sessions instead of a second kind of session. **Rationale**: the task lifecycle, the inbox and recovery stay as they are. The plan digest covers the grown plan, so the approval is recorded again.
- **Existing proof kept**: AC-3 in tests/gui/test_context_ai_actions.cpp (menusToolbarAndCreate), AC-4 in the same test and tests/core_standalone/contextual_actions_check.cpp.
