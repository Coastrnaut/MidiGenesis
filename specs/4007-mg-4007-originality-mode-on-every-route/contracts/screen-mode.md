# Contract: the mode of the originality check

- `score.screen` input: `mode`, optional, one of `top`, `all_voice`, `combined`. Another value is refused by the input form, which lists the three.
- `score.screen` result form: `screen.mode` (required, the same three words), `screen.error_rates` (required, object), `screen.outcome` with five words.
- `score.screen` without `mode`: the bytes of a call with `mode` `top`.
- Bundle: `originality_screen.json` is the report of the chosen mode with the piano-roll baseline. Without a choice: `top`.
- Window: the file has the mode that the page shows when the person exports. It equals the page's report when nothing changed since the run.
