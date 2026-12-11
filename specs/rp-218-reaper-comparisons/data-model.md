# Data model: REAPER comparisons (RP-218)

- **Comparison**: id (C1-C8), origin row, compared fields, tolerance, receipt source (MG id), outcome labels.
- **Fixture**: id (F01-F12 or D-nn for derivatives), event class, origin (synthetic / derivative with build and T2
  cell), definition, file sha256 (written before the first comparison).
- **Receipt** (from MG-1156): host build, script sha256, input sha256, output sha256 list, time EST.
- **Run row**: comparison id, fixture id, receipt citation, outcome (`match` / `mismatch (cause)` / `export_not_host` /
  `not_run (reason)`), list sha.
- State: list draft → committed (sha) → run rows appended; a list edit after commit makes a new dated version.
