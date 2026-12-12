# Data model: Theme check

- **ThemeSection**: `section` (index), `label`, `taggedNotes`, `realisedNotes`, `statements`, `share`, `realises`.
- **ThemeResult**: `theme` (motif id), `themeNotes`, `checkable`, `reason`, `sections` (only those with tagged notes).
- **ThemeCheckReport**: `checked`, `reason`, `mainTheme`, `sectionCount`, `taggedRecurrence`, `realisedRecurrence` (absent when
  the main theme is not checkable), `themes`, `findings`.
- Rules: `realisedNotes <= taggedNotes`; `realises` = share >= 0.5; `realisedRecurrence <= taggedRecurrence`.
