# Data model: MG-2128

- **RuleLevel**: Hard | Soft (names "hard", "soft").
- **EngineRule**: id, description, level, guaranteed.
- **RuleMeasure**: rule (EngineRule), checked, violations, rate (violations / checked, 0 when checked is 0), measured
  (true once counted).
- **RuleReport**: engine id, measures (one per listed rule, in list order), notes (render size).
- Rule order: span, positive_duration, velocity_range, register, scale, strong_beat_chord_tone, no_unison_overlap
  (register, scale and strong_beat_chord_tone omitted for drum and percussion roles).
