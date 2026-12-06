# Research: MG-747

## R1 Mark, not remove
- Decision: append a bracketed mark after each contradicted/unsupported statement; keep the received text beside it.
- Rationale: removal hides the model's behaviour (Clarifications Q1); FActScore-style atomic support (Min et al. 2023,
  doi:10.18653/v1/2023.emnlp-main.741) labels statements, it does not edit them. Construct: support by measured facts,
  not faithfulness to model internals (Jacovi and Goldberg 2020, doi:10.18653/v1/2020.acl-main.386).
- Alternatives: delete or rewrite statements (rejected: alters supported text, hides evidence).

## R2 Facts in product mode
- Decision: registry values + critic findings as located facts + score sections (plan D3).
- Rationale: these are exactly what the critique was given; the registry report is the one engine of `analyze --all`.
- Alternatives: direction facts against the song median (rejected: the MG-701 direction facts use the set median;
  mixing constructs would mislabel).

## R3 Song input spelling
- Decision: the studio's global `--input <mgl>` instead of a command-specific `--song`.
- Rationale: one song-loading path with its R6-061 errors (theory check, validity levels do the same); reversible.

## R4 Several located facts of one metric
- Decision: guard-level fact ordering (plan D2); the MG-741 matcher stays unchanged (passed-feature rule).
