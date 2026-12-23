# Contract: line endings in MGL text (MG-1979)

- A line break is `\r\n`, `\n`, or `\r` not followed by `\n` (the lexer's rule, now shared by fix helpers).
- Line and column numbers are 1-based and never count `\r`.
- A fix that inserts a line ends it with `\r\n` when the edited text's first line break is `\r\n`, else `\n`.
- `formatText` output always uses `\n` (unchanged).
- Stored plan text and its hashes are kept as received.
