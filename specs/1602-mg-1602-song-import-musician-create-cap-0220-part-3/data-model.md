# Data model

- `ChordEvent::estimated` (default false). JSON key `estimated`, boolean, only written when true; read as false when it is missing.
- Section made by the estimate: label = letter by first use + number of the occurrence ("A1", "B1", "A2"; after Z "S27"), type "custom", covering all bars.
- Import report codes: `import.sections_estimated`, `import.chords_estimated`, one line each with the number.
