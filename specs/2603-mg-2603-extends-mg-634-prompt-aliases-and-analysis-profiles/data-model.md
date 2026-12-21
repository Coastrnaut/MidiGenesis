# Data model: Prompt fields (MG-2603)

| Entity | Fields | Rule |
|--------|--------|------|
| Tempo word | word, kind (slow / fast / moderate), offset | whole word; first used, later ones named |
| Tempo resolution (added fields) | word, wordKind, wordPreset, otherWords, unusedWord | set only by applyTempoWords |
| Field text | durationText, meterText | the prompt text that stated it, "" when none |
