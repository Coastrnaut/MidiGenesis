# Data model: MG-893

## Parity map IA entry (docs/lab/reference/cli/parity-map.json, `ia.<item>`)
- `kind`: seam | divergent | exempt; `command`; `gui` hops; `reason` (divergent); `class` (exempt)
- `audit_reason` (new, optional): non-empty string. Required exactly when the audit map names `studio:<cmd>` for the
  item and the entry is not a seam on that same command (a disagreement row); forbidden otherwise (stale).

## Parity map command `export`
- `kind`: seam; `seam`: entry point text; `cli` and `gui` hops calling `exporter::exportBundle(` and setting
  `originalityScreen`; `golden`: true.

## Export params (studio catalog)
- `originality_screen` (boolean, optional): valid only with `format` = `package`; otherwise `studio.usage.originality_screen` (exit 2).

## Audit map row (tests/cli/studio/audit/coverage-map.json)
- `dialog:TakeReviewDialog`: `studio:proposals show` -> `none:playback`.
