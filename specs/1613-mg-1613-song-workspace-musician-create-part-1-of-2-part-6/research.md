# Research: Lyric prosody from the brief

- Decision: stress comes only from marks typed in the brief (AC-6: no claim of automatic stress detection). Notation:
  hyphen between syllables, apostrophe before a stressed syllable (as in dictionary stress notation), `/` or a new line
  between lines.
- Decision: eighth-note slots; strong slots per metre: 4/4 beats 1 and 3, 6/8 eighths 1 and 4, 12/8 eighths 1 and 7, all
  other metres beat 1. Rationale: textbook metric accent hierarchy (strong-weak alternation); kept small and explicit.
- Decision: pitches come from the composed lead (the note sounding at the onset), else the nearest chord tone to the last
  pitch. Rationale: this feature is prosody only; melody writing stays the engines' job.
- Alternative: syllable-to-note fitting inside each engine (rejected: touches every engine and its goldens).
