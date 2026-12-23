# Data model: MG-4136

- StatedLength: `seconds` (optional, 1..3600), `bars` (optional, 1..2048), `text` (the phrase as written); at most one of the two.
- PlanDefaults.statedBars: the bars a brief's text states, 0 when none; set by planDraftFromBrief, not stored, not compared.
- PlanBrief.targetSeconds: unchanged field, now also filled from the text (seconds and minutes).
