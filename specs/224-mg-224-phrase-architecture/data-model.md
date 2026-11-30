# Data model: MG-224

- **Structure** (enum): Sentence, ContrastingPeriod, CompoundPeriod, RoundedPhrase, SequenceToCadence, AntecedentExpansion, Elision, Truncation.
- **Function** (enum): BasicIdea, Repetition, ContrastingIdea, NewIdea, Continuation, Sequence, Extension, Return, Cadential.
- **Cadence** (enum): None, Half, Authentic.
- **Unit**: `function`, `startBar` (relative to plan start, >= 0), `bars` (>= 1), `material` (0 basic idea, 1 contrasting idea, 2 new idea, -1 none), `transpose` (scale steps), `cadence` (at the unit's end), `elided` (cadence lands on the first beat of the next unit's first bar).
- **PhraseSpan**: `startBar`, `bars`, `cadence`; consecutive spans overlap by exactly one bar iff elided.
- **PhrasePlan**: `structure`, `name`, `unitBars` (1..4), `totalBars`, `units` (contiguous, covering [0, totalBars)), `phrases`, `cadences` (bar, type, elided).
- **CadencePoint**: `bar` (relative), `type`, `elided`.
- Errors: `phrase.bad_param` (unit size), `phrase.infeasible` (no tonic or dominant pitch in register).
