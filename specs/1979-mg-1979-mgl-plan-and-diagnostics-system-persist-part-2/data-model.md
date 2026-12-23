# Data model: MG-1979

No stored data changes. Test-only entity:

| Form | Made from the LF text by |
|------|--------------------------|
| LF | as is |
| CRLF | every `\n` -> `\r\n` |
| CR | every `\n` -> `\r` |
| mixed | line i ends with `\n`, `\r\n`, `\r` in turn (i mod 3) |

Compared per form: `compositionSha256`, `writeSmf` bytes, `formatText`, diagnostics (code, severity, message, line,
column), and for each offered fix the applied text with endings made LF.
