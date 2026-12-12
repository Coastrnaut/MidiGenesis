# Contract: all-voice screen mode (MG-1241)

Extends `midigenesis.originality_screen/1` (MG-669 contract) additively.

## CLI
`midigenesis_ws studio screen --references REFS.json [--threshold X] [--mode top|all_voice] (--score|--input|--project)`
- `--mode` default `top`; other values: `studio.usage.mode`, exit 2, no report.

## Report
- `mode`: `top` | `all_voice` (always).
- all_voice only: `representations` (see data-model.md) and `representation_hits`; `detector` gains
  `all_voice_note`: "every voice line (MG-687 pitch-rank lines, top1..top8 and bottom1..bottom8) of every pitched track;
  where voices cross a rank line follows the pitch rank, not the musical line".
- Outcome rule (all_voice): `hit` when max top-line overlap >= threshold or any representation entry hits.
- Top mode: every MG-669 field unchanged; only `mode` is added.
