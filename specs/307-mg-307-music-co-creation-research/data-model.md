# Data model: MG-307

## StudyRow (table under "## Studies")
Columns: `Source | Study | Method | Sample | Verification | Key findings | Limits | Design implications | Features`.
- Source: one registered S3xx id; Verification equals that source's register `verification_level`.
- All cells non-empty; Features MG-302..MG-581. At least 5 rows; at least 2 with `full text`.

## ThemeRow (table under "## Synthesis")
Columns: `Theme | Studies | Decision | Features`. At least 4 rows; Studies cites at least 2 ids that appear in the
study table.
