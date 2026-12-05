# Data model: MGL grammar table (MG-724)

## GrammarProduction
| Field | Type | Rule |
|---|---|---|
| name | string | lower snake case, unique |
| kind | enum start, statement, item, operand, value | `document` and `patch` are `start` |
| rhs | string | ISO 14977 right-hand side without the final `;` |
| ast | string or null | a `struct` of the MGL AST, or null when the value is stored in the parent node |
| codes | list of strings | parse/lex diagnostic codes the production can raise (`mgl.parse.*`, `mgl.lex.*`) |
| follow | list of strings | semantic, time, compile, patch and lint codes that can follow (`mgl.sem.*`, `lint.*` ...) |
| limits | map keyword -> enum once, once_per_document, repeatable | context rules the grammar does not express |
| context | string | wrapping MGL text with one `%s` where the sentence goes (`%s` alone for whole documents) |
| sentences | list of strings, at least 1 | each parses inside `context` |
| note | string | short reading note |

Limit values: `once` = the keyword may start at most one item of its block (else `mgl.parse.duplicate_item`);
`once_per_document` = the statement may appear at most once in a document (else `mgl.parse.duplicate_statement`);
`repeatable` = no count limit.

## GrammarTerminal
| Field | Type | Rule |
|---|---|---|
| name | string | Integer, Decimal, Fraction, String, Identifier, Symbol, Keyword |
| pattern | string | ECMAScript regular expression matching the whole lexeme |
| limit | string | length or range limit |
| codes | list of strings | `mgl.lex.*` codes |
| examples | list of strings, at least 1 | each lexes to exactly one token of this class |

## Grammar document (`midigenesis.mgl.grammar.v1`)
`grammar` (id), `revision` (int), `table_sha256` (hex 64), `language` ("MGL 1"), `start` (["document","patch"]),
`notation` (object describing quoting), `keywords` (sorted list), `punctuation` (list), `terminals`, `productions`,
`semantics` ("docs/mgl/README.md"). `table_sha256` = sha256 of the compact dump of the document without `table_sha256`.
