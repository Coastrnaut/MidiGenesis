# Data model: MG-304

## GuidelineRow (Markdown table row under "## Traceability matrix")
| Field | Rule |
|---|---|
| ID | `G1`..`G18`, each exactly once |
| Guideline | published title (S310 Table 1 / S311) |
| Phase | one of Initially, During interaction, When wrong, Over time; must match the paper grouping (G1-2, G3-6, G7-11, G12-18) |
| Requirement | non-empty MidiGenesis requirement |
| Non-goal or adaptation | non-empty; never "not applicable" |
| Failure case | non-empty |
| Test | non-empty; prefixed `Automated:` or `Owner walkthrough:` |
| Features | one or more `MG-NNN`, 302 <= NNN <= 581 |
| Status | `planned` or `partially present (baseline)`; the latter requires an existing repository path in backticks in the row |
| Sources | includes S310 and S311 |

## ResearchSource (docs/research/sources.json entry, Round 3)
Existing required fields plus `method`, `alternatives`, `test` (non-empty strings); `id` in S310..S349;
`informs` includes the feature ID.
