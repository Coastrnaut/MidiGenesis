# Research: what a switch between A and B keeps

- **Decision**: a separate function for the elapsed-time rule, leaving `planAbSwitch` untouched. **Rationale**: today's
  positions and sentences are checked by existing tests and used by the aligned audition of 2 to 8 variants.
  **Alternatives**: a mode parameter on every planning function (more callers to change, no gain).
- **Decision**: elapsed time counts from the start of each song. **Rationale**: the acceptance text says "A at 10.0 s lands
  B at 10.0 s". **Alternatives**: from the start bar (would land elsewhere when the tempos differ before that bar).
- **Decision**: a loop keeps its bars; a landing outside moves to the start of the passage. **Rationale**: the musician
  named bars, and the player would otherwise sit outside its loop. **Alternatives**: move the loop to the same seconds
  (it would then cut notes in mid-bar).
- **Finding**: the controller already keeps settings such as the start bar and the side names across loads, so the choice
  follows the same pattern.
