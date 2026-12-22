# Paper v2 placeholder register (RP-184, 2026-12-05)

Every double-brace token of `sections-5-7-draft.md`, the schema source it is read from and the entry or feature that
produces it. Field paths follow the wording of the R6-002, R6-090, R6-230, R6-242 and R6-243 prompts
(`docs/lab/round6/prompts.md`); the prompts name files and contents in prose, so each path is confirmed against
the implemented JSON before substitution (README, step 2). Tokens under `regrade.*` come from this pre-build's own
worksheet after filling, not from the pack.

Tokens: 486.

| Token | Source | Field | Producer |
|---|---|---|---|
| `{{E01.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E01 (R6-022) |
| `{{E01.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E01 (R6-022) |
| `{{E01.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E01 (R6-022) |
| `{{E01.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E01 (R6-022) |
| `{{E01.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E01 (R6-022) |
| `{{E01.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E01 (R6-022) |
| `{{E02.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E02 (R6-053) |
| `{{E02.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E02 (R6-053) |
| `{{E02.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E02 (R6-053) |
| `{{E02.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E02 (R6-053) |
| `{{E02.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E02 (R6-053) |
| `{{E02.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E02 (R6-053) |
| `{{E02.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E02 (R6-053) |
| `{{E02.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E02 (R6-053) |
| `{{E02.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E02 (R6-053) |
| `{{E03.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E03 (R6-054) |
| `{{E03.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E03 (R6-054) |
| `{{E03.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E03 (R6-054) |
| `{{E03.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E03 (R6-054) |
| `{{E03.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E03 (R6-054) |
| `{{E03.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E03 (R6-054) |
| `{{E03.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E03 (R6-054) |
| `{{E03.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E03 (R6-054) |
| `{{E03.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E03 (R6-054) |
| `{{E04.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E04 (R6-020) |
| `{{E04.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E04 (R6-020) |
| `{{E04.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E04 (R6-020) |
| `{{E04.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E04 (R6-020) |
| `{{E04.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E04 (R6-020) |
| `{{E04.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E04 (R6-020) |
| `{{E04.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E04 (R6-020) |
| `{{E04.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E04 (R6-020) |
| `{{E04.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E04 (R6-020) |
| `{{E05.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E05 (R6-021) |
| `{{E05.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E05 (R6-021) |
| `{{E05.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E05 (R6-021) |
| `{{E05.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E05 (R6-021) |
| `{{E05.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E05 (R6-021) |
| `{{E05.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E05 (R6-021) |
| `{{E05.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E05 (R6-021) |
| `{{E05.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E05 (R6-021) |
| `{{E05.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E05 (R6-021) |
| `{{E06.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E06 (R6-031) |
| `{{E06.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E06 (R6-031) |
| `{{E06.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E06 (R6-031) |
| `{{E06.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E06 (R6-031) |
| `{{E06.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E06 (R6-031) |
| `{{E06.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E06 (R6-031) |
| `{{E06.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E06 (R6-031) |
| `{{E06.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E06 (R6-031) |
| `{{E06.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E06 (R6-031) |
| `{{E07.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E07 (R6-028) |
| `{{E07.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E07 (R6-028) |
| `{{E07.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E07 (R6-028) |
| `{{E07.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E07 (R6-028) |
| `{{E07.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E07 (R6-028) |
| `{{E07.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E07 (R6-028) |
| `{{E08.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E08 (R6-026) |
| `{{E08.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E08 (R6-026) |
| `{{E08.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E08 (R6-026) |
| `{{E08.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E08 (R6-026) |
| `{{E08.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E08 (R6-026) |
| `{{E08.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E08 (R6-026) |
| `{{E08.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E08 (R6-026) |
| `{{E08.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E08 (R6-026) |
| `{{E08.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E08 (R6-026) |
| `{{E08.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E08 (R6-026) |
| `{{E09.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E09 (R6-050) |
| `{{E09.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E09 (R6-050) |
| `{{E09.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E09 (R6-050) |
| `{{E09.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E09 (R6-050) |
| `{{E09.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E09 (R6-050) |
| `{{E10.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E10 (R6-051) |
| `{{E10.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E10 (R6-051) |
| `{{E10.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E10 (R6-051) |
| `{{E10.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E10 (R6-051) |
| `{{E10.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E10 (R6-051) |
| `{{E10.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E10 (R6-051) |
| `{{E10.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E10 (R6-051) |
| `{{E10.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E10 (R6-051) |
| `{{E10.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E10 (R6-051) |
| `{{E11.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E11 (R6-052) |
| `{{E11.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E11 (R6-052) |
| `{{E11.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E11 (R6-052) |
| `{{E11.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E11 (R6-052) |
| `{{E11.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E11 (R6-052) |
| `{{E13.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E13 (R6-046) |
| `{{E13.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E13 (R6-046) |
| `{{E13.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E13 (R6-046) |
| `{{E13.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E13 (R6-046) |
| `{{E13.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E13 (R6-046) |
| `{{E14.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E14 (R6-033) |
| `{{E14.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E14 (R6-033) |
| `{{E14.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E14 (R6-033) |
| `{{E14.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E14 (R6-033) |
| `{{E14.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E14 (R6-033) |
| `{{E15.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E15 (R6-048) |
| `{{E15.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E15 (R6-048) |
| `{{E15.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E15 (R6-048) |
| `{{E15.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E15 (R6-048) |
| `{{E15.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E15 (R6-048) |
| `{{E15.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E15 (R6-048) |
| `{{E17.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E17 (R6-055) |
| `{{E17.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E17 (R6-055) |
| `{{E17.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E17 (R6-055) |
| `{{E17.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E17 (R6-055) |
| `{{E17.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E17 (R6-055) |
| `{{E17.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E17 (R6-055) |
| `{{E17.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E17 (R6-055) |
| `{{E17.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E17 (R6-055) |
| `{{E17.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E17 (R6-055) |
| `{{E26.result.differing_entries}}` | R6-002 result (results/E-NN/result.md + manifest.json) | entries owning differing files | E26 (R6-087) |
| `{{E26.result.differing_file_count}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of differing content files | E26 (R6-087) |
| `{{E26.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E26 (R6-087) |
| `{{E26.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E26 (R6-087) |
| `{{E26.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | file-level identity rate A vs B | E26 (R6-087) |
| `{{E26.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E26 (R6-087) |
| `{{E26.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E26 (R6-087) |
| `{{E29.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E29 (R6-097) |
| `{{E29.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E29 (R6-097) |
| `{{E29.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E29 (R6-097) |
| `{{E29.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E29 (R6-097) |
| `{{E29.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E29 (R6-097) |
| `{{E29.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E29 (R6-097) |
| `{{E29.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E29 (R6-097) |
| `{{E29.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E29 (R6-097) |
| `{{E29.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E29 (R6-097) |
| `{{E29.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E29 (R6-097) |
| `{{E31.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E31 (R6-104) |
| `{{E31.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E31 (R6-104) |
| `{{E31.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E31 (R6-104) |
| `{{E31.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E31 (R6-104) |
| `{{E31.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E31 (R6-104) |
| `{{E31.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E31 (R6-104) |
| `{{E31.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E31 (R6-104) |
| `{{E31.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E31 (R6-104) |
| `{{E31.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E31 (R6-104) |
| `{{E32.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E32 (R6-105) |
| `{{E32.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E32 (R6-105) |
| `{{E32.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E32 (R6-105) |
| `{{E32.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E32 (R6-105) |
| `{{E32.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E32 (R6-105) |
| `{{E32.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E32 (R6-105) |
| `{{E32.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E32 (R6-105) |
| `{{E32.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E32 (R6-105) |
| `{{E32.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E32 (R6-105) |
| `{{E34.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E34 (R6-118) |
| `{{E34.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E34 (R6-118) |
| `{{E34.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E34 (R6-118) |
| `{{E34.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E34 (R6-118) |
| `{{E34.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E34 (R6-118) |
| `{{E35.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E35 (R6-119) |
| `{{E35.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E35 (R6-119) |
| `{{E35.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E35 (R6-119) |
| `{{E35.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E35 (R6-119) |
| `{{E35.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E35 (R6-119) |
| `{{E36.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E36 (R6-120) |
| `{{E36.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E36 (R6-120) |
| `{{E36.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E36 (R6-120) |
| `{{E36.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E36 (R6-120) |
| `{{E36.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E36 (R6-120) |
| `{{E39.result.labels.E02}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E03}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E04}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E05}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E06}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E08}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E10}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E17}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E29}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E31}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E32}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E43}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E47}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E50}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E52}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E59}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.labels.E63}}` | R6-002 result of E39 | robustness label of this primary (robust, mixed, fragile) | E39 (R6-128) |
| `{{E39.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E39 (R6-128) |
| `{{E39.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E39 (R6-128) |
| `{{E39.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E39 (R6-128) |
| `{{E39.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E39 (R6-128) |
| `{{E39.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E39 (R6-128) |
| `{{E41.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E41 (R6-143) |
| `{{E41.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E41 (R6-143) |
| `{{E41.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E41 (R6-143) |
| `{{E41.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E41 (R6-143) |
| `{{E41.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E41 (R6-143) |
| `{{E42.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E42 (R6-144) |
| `{{E42.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E42 (R6-144) |
| `{{E42.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E42 (R6-144) |
| `{{E42.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E42 (R6-144) |
| `{{E42.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E42 (R6-144) |
| `{{E43.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E43 (R6-148) |
| `{{E43.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E43 (R6-148) |
| `{{E43.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E43 (R6-148) |
| `{{E43.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E43 (R6-148) |
| `{{E43.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E43 (R6-148) |
| `{{E43.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E43 (R6-148) |
| `{{E43.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E43 (R6-148) |
| `{{E43.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E43 (R6-148) |
| `{{E43.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E43 (R6-148) |
| `{{E44.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E44 (R6-149) |
| `{{E44.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E44 (R6-149) |
| `{{E44.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E44 (R6-149) |
| `{{E44.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E44 (R6-149) |
| `{{E44.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E44 (R6-149) |
| `{{E46.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E46 (R6-157) |
| `{{E46.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E46 (R6-157) |
| `{{E46.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E46 (R6-157) |
| `{{E46.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E46 (R6-157) |
| `{{E46.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E46 (R6-157) |
| `{{E47.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E47 (R6-163) |
| `{{E47.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E47 (R6-163) |
| `{{E47.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E47 (R6-163) |
| `{{E47.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E47 (R6-163) |
| `{{E47.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E47 (R6-163) |
| `{{E47.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E47 (R6-163) |
| `{{E47.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E47 (R6-163) |
| `{{E47.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E47 (R6-163) |
| `{{E47.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E47 (R6-163) |
| `{{E48.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E48 (R6-164) |
| `{{E48.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E48 (R6-164) |
| `{{E48.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E48 (R6-164) |
| `{{E48.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E48 (R6-164) |
| `{{E48.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E48 (R6-164) |
| `{{E49.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E49 (R6-174) |
| `{{E49.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E49 (R6-174) |
| `{{E49.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E49 (R6-174) |
| `{{E49.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E49 (R6-174) |
| `{{E49.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E49 (R6-174) |
| `{{E50.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E50 (R6-175) |
| `{{E50.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E50 (R6-175) |
| `{{E50.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E50 (R6-175) |
| `{{E50.result.optional_arm_status}}` | R6-002 result (results/E-NN/result.md + manifest.json) | optional arm run or not run | E50 (R6-175) |
| `{{E50.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E50 (R6-175) |
| `{{E50.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E50 (R6-175) |
| `{{E50.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E50 (R6-175) |
| `{{E50.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E50 (R6-175) |
| `{{E50.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E50 (R6-175) |
| `{{E50.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E50 (R6-175) |
| `{{E51.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E51 (R6-179) |
| `{{E51.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E51 (R6-179) |
| `{{E51.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E51 (R6-179) |
| `{{E51.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E51 (R6-179) |
| `{{E51.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E51 (R6-179) |
| `{{E52.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E52 (R6-180) |
| `{{E52.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E52 (R6-180) |
| `{{E52.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E52 (R6-180) |
| `{{E52.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E52 (R6-180) |
| `{{E52.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E52 (R6-180) |
| `{{E52.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E52 (R6-180) |
| `{{E52.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E52 (R6-180) |
| `{{E52.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E52 (R6-180) |
| `{{E52.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E52 (R6-180) |
| `{{E56.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E56 (R6-198) |
| `{{E56.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E56 (R6-198) |
| `{{E56.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E56 (R6-198) |
| `{{E56.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E56 (R6-198) |
| `{{E56.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E56 (R6-198) |
| `{{E57.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E57 (R6-221) |
| `{{E57.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E57 (R6-221) |
| `{{E57.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E57 (R6-221) |
| `{{E57.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E57 (R6-221) |
| `{{E57.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E57 (R6-221) |
| `{{E58.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E58 (R6-222) |
| `{{E58.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E58 (R6-222) |
| `{{E58.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E58 (R6-222) |
| `{{E58.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E58 (R6-222) |
| `{{E58.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E58 (R6-222) |
| `{{E59.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E59 (R6-223) |
| `{{E59.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E59 (R6-223) |
| `{{E59.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E59 (R6-223) |
| `{{E59.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E59 (R6-223) |
| `{{E59.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E59 (R6-223) |
| `{{E59.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E59 (R6-223) |
| `{{E59.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E59 (R6-223) |
| `{{E59.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E59 (R6-223) |
| `{{E59.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E59 (R6-223) |
| `{{E60.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E60 (R6-225) |
| `{{E60.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E60 (R6-225) |
| `{{E60.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E60 (R6-225) |
| `{{E60.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E60 (R6-225) |
| `{{E60.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E60 (R6-225) |
| `{{E63.result.coverage}}` | R6-002 result (results/E-NN/result.md + manifest.json) | coverage table summary | E63 (R6-226) |
| `{{E63.result.mde}}` | R6-002 result (results/E-NN/result.md + manifest.json) | minimum detectable effect at achieved n | E63 (R6-226) |
| `{{E63.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E63 (R6-226) |
| `{{E63.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E63 (R6-226) |
| `{{E63.result.primary.ci_high}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval upper bound | E63 (R6-226) |
| `{{E63.result.primary.ci_low}}` | R6-002 result (results/E-NN/result.md + manifest.json) | interval lower bound | E63 (R6-226) |
| `{{E63.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E63 (R6-226) |
| `{{E63.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E63 (R6-226) |
| `{{E63.result.primary.raw_p}}` | R6-002 result (results/E-NN/result.md + manifest.json) | raw p of the primary | E63 (R6-226) |
| `{{E64.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E64 (R6-228) |
| `{{E64.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E64 (R6-228) |
| `{{E64.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E64 (R6-228) |
| `{{E64.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E64 (R6-228) |
| `{{E64.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E64 (R6-228) |
| `{{E65.result.n}}` | R6-002 result (results/E-NN/result.md + manifest.json) | number of distinct units (cases) | E65 (R6-229) |
| `{{E65.result.outcome_reason}}` | R6-002 result (results/E-NN/result.md + manifest.json) | recorded not_estimable or not_run reason | E65 (R6-229) |
| `{{E65.result.primary.estimate}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary point estimate | E65 (R6-229) |
| `{{E65.result.primary.name}}` | R6-002 result (results/E-NN/result.md + manifest.json) | primary metric name | E65 (R6-229) |
| `{{E65.result.violations}}` | R6-002 result (results/E-NN/result.md + manifest.json) | violation count and named failing items | E65 (R6-229) |
| `{{claim_table.C01-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C01-R4.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C02-R1.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C04-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C05-R2.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C05-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C06-R1.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C07-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C09-R1.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C13-R1.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C13-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C15-R2.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C16-R1.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C17-R3.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C18-R2.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{claim_table.C18-R4.after_status}}` | R6-242 claim-table.json | after status of the reason | R6-242 |
| `{{evidence_build.fixture_set_hash}}` | R6-230 evidence-build.json | fixture-set hash | R6-230 |
| `{{evidence_build.release.compiler_version}}` | R6-230 evidence-build.json | release configuration: compiler full version | R6-230 |
| `{{evidence_build.source_commit}}` | R6-230 evidence-build.json | source commit of the freeze | R6-230 |
| `{{family_table.C01-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C01-R3.members.E63.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C01-R4.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C01-R4.members.E52.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C02-R1.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C02-R1.members.E02.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C04-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C04-R3.members.E47.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C05-R2.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C05-R2.members.E05.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C05-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C05-R3.members.E50.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C06-R1.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C06-R1.members.E29.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C07-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C07-R3.members.E06.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C09-R1.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C09-R1.members.E08.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C13-R1.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C13-R1.members.E43.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C13-R1.members.E59.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C13-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C13-R3.members.E10.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C15-R2.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C15-R2.members.E04.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C16-R1.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C16-R1.members.E03.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C17-R3.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C17-R3.members.E17.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C18-R2.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C18-R2.members.E31.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.C18-R4.m}}` | R6-242 family-table.json | preregistered member count | R6-242 |
| `{{family_table.C18-R4.members.E32.holm_p}}` | R6-242 family-table.json | Holm-adjusted p of this member | R6-242 |
| `{{family_table.round_level.newly_backed_count}}` | R6-242 family-table.json | reasons newly backed with Holm across all registered primaries (m = 17) | R6-242 |
| `{{regrade.C01-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C01-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C01-R4.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C01-R4.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C01.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C01.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C01.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C01.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C02-R1.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C02-R1.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C02.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C02.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C02.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C02.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C03.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C03.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C03.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C03.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C04-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C04-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C04.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C04.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C04.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C04.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C05-R2.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C05-R2.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C05-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C05-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C05.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C05.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C05.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C05.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C06-R1.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C06-R1.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C06.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C06.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C06.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C06.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C07-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C07-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C07.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C07.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C07.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C07.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C08.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C08.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C08.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C08.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C09-R1.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C09-R1.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C09.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C09.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C09.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C09.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C10.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C10.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C10.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C10.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C11.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C11.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C11.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C11.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C12.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C12.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C12.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C12.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C13-R1.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C13-R1.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C13-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C13-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C13.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C13.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C13.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C13.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C14.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C14.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C14.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C14.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C15-R2.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C15-R2.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C15.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C15.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C15.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C15.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C16-R1.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C16-R1.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C16.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C16.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C16.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C16.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C17-R3.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C17-R3.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C17.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C17.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C17.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C17.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C18-R2.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C18-R2.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C18-R4.effect}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | effect label by C-3 | RP-184 worksheet |
| `{{regrade.C18-R4.grade_after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reason grade after by G-1 | RP-184 worksheet |
| `{{regrade.C18.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C18.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C18.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C18.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C19.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C19.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C19.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C19.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.C20.after}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claim grade after the experiments by rule | RP-184 worksheet |
| `{{regrade.C20.fallen}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect falls | RP-184 worksheet |
| `{{regrade.C20.strengthened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect strengthens | RP-184 worksheet |
| `{{regrade.C20.weakened}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with effect weakens | RP-184 worksheet |
| `{{regrade.contrary_claims}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claims with a fallen reason | RP-184 worksheet |
| `{{regrade.contrary_reasons}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with a contrary family outcome | RP-184 worksheet |
| `{{regrade.deviation_count}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | rows in deviation-log.md | RP-184 worksheet |
| `{{regrade.fragile_primaries}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | entries whose primary E39 labels fragile | RP-184 worksheet |
| `{{regrade.missing_reasons}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons whose family members ended not_run or not_estimable | RP-184 worksheet |
| `{{regrade.null_reasons}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | reasons with a null family outcome | RP-184 worksheet |
| `{{regrade.totals.A}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claims graded A after | RP-184 worksheet |
| `{{regrade.totals.B}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claims graded B after | RP-184 worksheet |
| `{{regrade.totals.C}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claims graded C after | RP-184 worksheet |
| `{{regrade.totals.D}}` | this pre-build: regrade-worksheet.csv after filling (decision-rules.md) | claims graded D after | RP-184 worksheet |
| `{{release.content_root_hash}}` | R6-090 release-manifest.json | content root hash of the bundle | R6-090 |
| `{{release.entry_count}}` | R6-090 release-manifest.json | number of registered entries listed | R6-090 |
| `{{release.not_estimable_count}}` | R6-090 release-manifest.json | entries with outcome not_estimable | R6-090 |
| `{{release.not_run_count}}` | R6-090 release-manifest.json | entries with outcome not_run | R6-090 |
| `{{release.rerun_count}}` | R6-090 release-manifest.json | results re-run on the evidence build | R6-090 |
| `{{release.reused_count}}` | R6-090 release-manifest.json | results reused on the reuse key | R6-090 |
| `{{reproduce.first_difference}}` | R6-243 reproduce-report.json | first differing number | R6-243 |
| `{{reproduce.outcome}}` | R6-243 reproduce-report.json | reproduced \| differs \| wrong_build | R6-243 |
