# Data model: MG-892

- **clock option**: string `YYYY-MM-DDTHH:MM:SSZ` or `YYYY-MM-DDTHH:MM:SS.mmmZ`, a real UTC date-time; optional on
  `op plan` and `op run`; never inherited between verbs.
- **plan.json `runner_argv`**: unchanged without the option; with it, contains `--clock T` after the build arguments.
- **runner child record argv**: contains `--clock T` when given (a clock is not secret-like).
- **runner manifest.json**: `started_utc`, `ended_utc` equal T when pinned.
