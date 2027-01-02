# Data model: MG-4999

- CliProgram.idleTimeoutMs: shipped 600000 (= timeoutMs). A test may set less.
- CliProgram.noOutputMs: shipped 300000 (= factory::kNoOutputSeconds x 1000). A test may set less; 0 = no notice.
- Waiting notice: shown once for each such silence, never after Stop or the end.
