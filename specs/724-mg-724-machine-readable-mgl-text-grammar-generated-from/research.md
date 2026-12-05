# Research: Machine-readable MGL text grammar (MG-724, R6-166)

## R1 Generated vs hand-written grammar
- Decision: one production table in mg_core generates both forms; a conformance test checks it against the lexer and
  parser (Clarification Q1).
- Rationale: grammar-based test generation (Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972,
  doi:10.1007/BF01932308) and grammar-based fuzzing (Godefroid, Kiezun & Levin 2008, doi:10.1145/1375581.1375607;
  Aschermann et al. 2019, doi:10.14722/ndss.2019.23412) need a grammar that matches the real parser; a table in the
  same module as the parser, tested sentence by sentence, keeps that true. The MG-149 contract shows the failure mode of a
  hand-written grammar: it names 31 of today's 53 keywords.
- Alternatives: generating the parser from the grammar (rejected: rewrites a tested parser with diagnostics and
  recovery); deriving the grammar by instrumenting the parser (rejected: large change, no gain over sentence checks).

## R2 Notation
- Decision: ISO/IEC 14977 EBNF (`=`, `,`, `|`, `[ ]`, `{ }`, `( )`, `;`), keywords double-quoted, identifier values
  single-quoted, token classes by name.
- Rationale: standard, readable, and the quote convention lets tools tell reserved words from enumerated identifier
  values (which are case-insensitive and stored lowercase).
- Alternatives: W3C EBNF or ABNF (less common for language references); grammar.md's informal style (no
  concatenation operator, ambiguous for tools).

## R3 JSON grammar and its schema
- Decision: `midigenesis.mgl.grammar.v1` object with sorted keys (mg::Json canonical dump), validated by the existing
  `validateJsonSchema` subset against a generated JSON Schema (draft 2020-12 keywords of that subset only).
- Rationale: reuses a tested validator; no new dependency; schema and grammar come from one module.

## R4 Freshness and line ends
- Decision: committed files byte-identical to the export; `docs/mgl/grammar/* -text` in `.gitattributes`.
- Rationale: the working copy uses CRLF conversion for text files; without `-text` a checkout would differ from the LF
  export and the stale check would compare line ends instead of content.

## R5 Keyword count
- Decision: target = the lexer's keyword count at run time (53 now). The plan text's 51 predates two keywords.
