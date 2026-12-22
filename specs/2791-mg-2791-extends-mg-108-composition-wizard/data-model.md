# Data model

- **Wizard dials**: complexity, creativity in 0..1 (slider / 100), 0.5 by default.
- **ComposeRequest changes**: `sections[i].energy` = clamp(energy + (complexity - 0.5) x 0.6, 0, 1); creativity <= 0.3:
  `shareLabelMaterial` = `reuseTheme` = true; creativity >= 0.7: `roleParams[Lead]["chord_snap"]` = 0 when it was set.
