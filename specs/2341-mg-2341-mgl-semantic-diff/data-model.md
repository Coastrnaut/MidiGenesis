# Data Model: MG-2341

- **Canonical form**: the formatter's text for a plan, split on line feeds (no trailing empty line).
- **Line difference**: `-` (line only in A) or `+` (line only in B), in document order.
- **Summary**: `same: A B`, or `differ: N removed, M added` with N, M the counts of `-` and `+` lines.
