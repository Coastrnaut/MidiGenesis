# Contract: `ai::applyWizardDials(gen::ComposeRequest&, double complexity, double creativity)`

| Input | Change |
|-------|--------|
| complexity == 0.5 and 0.3 < creativity < 0.7 | none (byte-identical request) |
| complexity != 0.5 | each section energy + (complexity - 0.5) x 0.6, clamped to 0..1 |
| creativity <= 0.3 | shareLabelMaterial = true, reuseTheme = true |
| creativity >= 0.7 | lead chord_snap = 0 (only where the request sets it) |

Values outside 0..1 are clamped first. Deterministic; no I/O.
