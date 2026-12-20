# Data model: MG-1696 AC-1

**Fallback notice line** (string, derived, never stored with the song):
- from one ComposeReport::Fallback: section label, track name, requested engine, used engine (empty = silent).
- order: the report's order. One line per report entry.
- lifetime: kept by the window for the last completed compose job only (replaced by the next one; empty when none).
