# Data model: MG-5320

No stored data changes.

| Thing | Meaning | Rule |
|---|---|---|
| Control escape | backslash, then n, t, r, b, f, or u with four hex digits | the byte after it can begin a word, a path or a key; inside a form that allows blanks, the ones for line break, tab and carriage return are a blank |
| Escaped quote mark | quote mark after an odd number of backslashes | those backslashes are never a part of the value before them |
| Closing quote mark | quote mark after no or an even number of backslashes | as today |
| Grammar's own text | a pattern or an example of a terminal of MGL's grammar, whole, as JSON writes it with its quote marks | closed list read from the grammar; no network path |
| Masked text | result of the one masking step | masking it again changes nothing |
