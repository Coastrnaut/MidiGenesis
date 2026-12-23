# Data Model: MG-2421

| Declaration name | Song metadata key | Example value | Read by |
|---|---|---|---|
| tensions | analysis.tensions | `2,9` | harmonic metrics |
| swing | analysis.swing | `0.666667` | rhythm metrics (deswing) |
| style | analysis.style | `electronic` | style metrics |

Mark: text event (FF 01) `mg:declare <name> <value>`, first track, tick 0, written in the order tensions, swing, style.
Validation: name one of the three; value 1..64 characters, no control characters; a repeated name keeps the first.
Invalid mark: left out, warning `import.declaration_text_ignored`.
