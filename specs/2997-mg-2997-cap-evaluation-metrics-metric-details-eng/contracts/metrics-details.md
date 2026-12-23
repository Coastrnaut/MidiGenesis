# Contract: `studio metrics details <metric-id> [--track NAME] --input SONG`

- Ids: harmony.chord_tone_duration, form.repeated_block_coverage, texture.onset_alignment_excess, groove.complementary_coverage.
- Result: `mg.metric.details/1` (data-model.md). raw and value equal `analyze --all` for the same song.
- Exit 2: unknown id (`analysis.details.unknown_metric`), bad or misplaced `--track` (`analysis.details.track`). Exit 1: `analysis.details.parity` (never expected; a guard).
- Read-only; nothing is written; no provider.
