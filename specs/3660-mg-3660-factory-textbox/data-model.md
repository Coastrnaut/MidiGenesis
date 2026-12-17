# Data model: MG-3660

- **Chosen AI**: `cli` | `api` | none (from the MG-3655 verb routes).
- **Refusal**: code `ai.backend.unavailable`; text "<AI> is chosen but cannot be used now: <reason>. Nothing was sent and
  no offline song was made."; action "Fix it in AI settings, or press Make an offline song instead."
- **Offline button**: hidden | shown (after the refusal); hidden again on text change or Create.
- **New-song window**: staging memory workspace -> (Apply of a valid Create) -> new song folder attached and imported ->
  window closes. Close or an invalid reply: nothing written.
