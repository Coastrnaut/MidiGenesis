# Contract: studio song create / status (mg.studio.cli/1)

`studio song create --brief FILE [--provider mock:<script>|replay:<audit>] [--until brief|plan|review|generate|approve]
[--approve] [--resume] [--abandon-uncertain] [--fallback offline] [--seed N] [--out FILE.mid] [--plan-out FILE.mgl]
[--project DIR|--input FILE] [--dry-run]`

`--out` writes the draft head as SMF and `--plan-out` the generation plan MGL after `generate` (also with `--input`
and `--dry-run`), so a run that persists nothing can still be scored with `studio adherence`.

| Exit | Code | When |
|------|------|------|
| 0 | - | step reached (or awaiting_approval) |
| 2 | studio.usage.until, studio.usage.approve | unknown `--until`; `--approve` with `--until` before approve |
| 3 | studio.io.brief | brief file missing |
| 4 | studio.parse.brief | brief not JSON |
| 5 | studio.validation.brief, studio.song.plan | brief out of range; reviewed plan does not validate, or the model's plan was refused after one repair without `--fallback offline` |
| 7 | studio.provider.unavailable_in_cli, studio.song.uncertain, studio.song.exists | local/claude spec; uncertain request on resume; flow of this brief exists without `--resume` |
| 8 / 9 | studio.consent.* / studio.budget.* | MG-685 gates, before any send |
| 10 | studio.provider.<failure> | provider failure; `result.fallback {used:false, reason}` |

`studio song status [--brief FILE | --branch song-...] [--project DIR|--input FILE]`: read-only, exit 0/1/2/3/4/5.

A mock or replay plan reply is the JSON object `{"mgl": "<MGL plan>"}` (MG-685 passes JSON object replies only).
Result fields: data-model.md. Catalog rows: writes (create), read (status).
