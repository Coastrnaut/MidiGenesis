# Data model: MG-1970

NameFinding: code (`mgl.name.invisible_code_point` | `mgl.name.reserved`), kind (title | track | section | theme |
phrase | harmony | patch), name (sanitized), codePoints [{value U+XXXX, name, firstColumn}], location, path (JSON pointer).
Severity: warning on read; the commit path turns any finding into the refusal `ws.plan.name`.
