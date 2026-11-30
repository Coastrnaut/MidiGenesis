# Data model: MG-149

| Entity | Fields | Rules |
|---|---|---|
| `ParseLimits` | `lex` (`LexLimits`), `maxDepth` = 8 (nested repeat groups), `maxDiagnostics` = 100 | |
| `ParseResult` | `document` (optional `Document`), `diagnostics` | document present iff no error diagnostics |
| AST nodes | as MG-147 data model; `loc` filled with the statement/item keyword location | `loc` not serialized |
