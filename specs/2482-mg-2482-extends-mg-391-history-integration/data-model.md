# Data Model: MG-2482

No new stored data. Test-side records:

- **AlternateProbe**: revision id, envelope hash, loads (bool), rejected (bool), latest rationale, diff-vs-main text.
  Valid when loads, hash equals the saved hash, rejected matches the latest record.
- **HistoryView**: manifest JSON text, branch heads (name to token), names (name=revision), diffs (text per chosen pair),
  searches (query label to ordered sequences). Equality is field-wise exact.

State of an alternate: saved → rejected → (reinstated → rejected)* → removed only by confirmed cleanup.
