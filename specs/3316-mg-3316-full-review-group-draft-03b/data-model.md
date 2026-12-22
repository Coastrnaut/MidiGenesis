# Data model: MG-3316

- StagedFinding: property (key | tempo | metre); stage (parse | realisation); expected (asked or planned value text); actual (planned or realised value text); location (`plan header` or MG-1054's location text); evidence (`brief` for parse; `notes`, `event_map` or `default` for realisation).
- PropertyVerdict: property; label (honoured | coincidental default | unknown | mismatched | not estimable); findings (parse before realisation); text().
- Label rule: any finding -> mismatched; else realisation not estimable or no plan value -> not estimable / unknown; else brief stated -> honoured; else coincidental default.
