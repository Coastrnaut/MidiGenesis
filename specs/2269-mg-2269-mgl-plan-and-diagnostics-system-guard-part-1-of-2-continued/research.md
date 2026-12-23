# Research: MG-2269

- Decision: a structured `progression` field, not parsing roman numerals out of the prompt text. Rationale: prose
  parsing is ambiguous ("I" the pronoun, "V" in names); a field is testable. Alternative: prompt parsing (rejected).
- Decision: compare chords as the plan places them (`realizeHarmony`), not the generated notes. Rationale: AC-1 compares
  plan to brief, generator-free, deterministic. Alternative: analyse compiled chords (rejected: needs compile, seeds).
- Decision: triad class from interval sets. Rationale: "extensions ignored" maps every 7th/9th chord to its triad.
- Decision: notes only (advisory). Rationale: AC-1 says advisory; the exit code and plan validity stay as they are.
- Decision: AC-2 is MG-1966 FR-005. Rationale: one check, one set of codes; this id adds its acceptance test.
- Decision: compared once from bar 1. Rationale: smallest testable reading; cycling would flag every later section that
  uses another harmony.
