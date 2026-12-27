# Data Model: MG-2010
- **InboxItem.equivalentHead**: bool, in memory only; true iff stale and base envelope hash == head envelope hash.
- **ReplacementPreview** (existing, MG-1454): original, replacement, checkedRevision, reasons, recorded.
- No new stored record type; rebase records are MG-365's.
