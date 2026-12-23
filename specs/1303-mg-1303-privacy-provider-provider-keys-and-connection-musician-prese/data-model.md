# Data model: MG-1303

- **ConnectProblem**: none | key | key_custody | connection | cancelled.
- **ConnectPresentation**: `problem`, `keepDialogOpen` (true for key, key_custody, connection; false for none after a
  successful connect; cancelled: true, nothing announced), `statusFailure` (`std::optional<ProviderFailure>`, set only for
  connection, kind and HTTP status only), `message` (the connect error message, already redacted).
- **RemedyKind**: billing | overload | rate_limit | key | permission | network | timeout | request | other.
- **ProviderErrorNotice**: `title`, `remedyKind`, `remedy` (non-empty), `httpStatus`. Never key, prompt or response text.
- **CliSetupSummary**: `workFolder`, `program`, `cliVersion`, `args` (vector, `<system text>` and `<prompt>`
  placeholders), `programFound`, `text` (canonical, one item per line), `sha256`.
- **Route settings `setup_confirmed`** (optional object): `{"sha256": "<64 hex>", "at": "<ISO UTC>"}`; written only when
  set; absent with `chosen: true` = old route (stays on).
