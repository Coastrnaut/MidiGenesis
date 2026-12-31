# Research: MG-1979

- Decision: prove with a run-time conversion test over the existing corpus. Rationale: covers every reader at once;
  no CRLF files in git (line-ending normalisation could silently undo them). Alternative: committed CRLF fixtures with
  `-text` (rejected: fragile and duplicates fixtures).
- Decision: change only `lineStart`/`lineEnd` in fixits.cpp. Rationale: the only line counter found that disagrees with
  the lexer (it ignores lone CR). Alternative: normalise text before parsing (rejected: offsets in diagnostics and fixes
  would then point into a different byte string than the file).
- Decision: inserted fix lines use CRLF when the file's first line break is CRLF. Rationale: keeps a CRLF file
  consistent; LF files unchanged. Alternative: always LF (gives mixed files).
- Decision: compare diagnostics by code, severity, message, line and column, not byte offset. Rationale: offsets differ
  legitimately (one extra byte per line); fixes are compared after applying them and normalising endings.

Planted faults (for tasks.md): F1 the lexer counts `\r` as a column (no visible effect: the LF of the same line break sets the column back, see T011); F2 `lineStart` back to
`\n`-only (CR-only fix lands on line 1); F3 `fixUnclosed` inserts `\n` in a CRLF file (fix result not CRLF).
