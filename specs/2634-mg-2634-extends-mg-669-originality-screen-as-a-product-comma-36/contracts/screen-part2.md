# Contract: screen part 2

- `studio screen --references R --score S [--compare-detectors] [--tracks A,B] [--bars F-L] [--uncertainty]`; `score.screen` takes `compare_detectors`, `tracks`, `bars`, `uncertainty`.
- Bad `--bars` text or F > L: `studio.usage.bars`, exit 2. Unknown track or bars outside the song: `studio.validation.source` with `[screen.scope]`, exit 5 as other validation errors (the studio exit table: 5 validation).
- Without the options: output byte-identical. Detection, thresholds, outcome rules and published counts unchanged.
