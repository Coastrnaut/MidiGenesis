# Research: MG-225 Melodic expectation

Concepts only; no code, coefficients or melodies copied.

1. **Implication-realization (Narmour 1990)**: after a small interval a listener expects continuation in the same direction with a similar interval; after a large interval, a reversal and a smaller interval. Decision: encode registral direction and intervallic difference as binary components with an original large-interval threshold (6 semitones).
2. **Simplified readings (e.g. Schellenberg 1997)**: proximity and pitch reversal explain much of the variance. Decision: proximity carries the largest weight (0.4); we do not use any published regression coefficients.
3. **Registral return**: a return to within two semitones of the pitch before last. Weight 0.15.
4. **Gap-fill (Meyer 1956)**: leaps tend to be followed by motion filling the gap. Decision: the leap-compensation variant requires recovering at least half the leap within three notes using contrary 2-4 semitone steps.
5. **Expectation and surprise (Huron 2006, ITPRA)**: surprise as low-probability events. Decision: the controlled-surprise variant places exactly k notes per phrase below a score threshold (0.35), each resolved by a high-expectancy note (>= 0.6).
6. **Arch contour with a focal point**: an arch is a common phrase contour (Huron 1996). Decision: a unique highest note at a parameterised position, approached by a rising and left by a falling target line.
7. **Repetition avoidance**: original rule set (no repeated interval trigram, no pitch within the last three notes).

Alternatives considered: probabilistic n-gram models (rejected: would need a corpus and would edge toward model replication); a learned expectancy model (out of scope by product direction).
