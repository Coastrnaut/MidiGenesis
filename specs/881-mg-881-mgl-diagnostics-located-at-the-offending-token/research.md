# Research (MG-881)

- Decision: side table keyed by JSON pointer. Rationale: every stage already reports a JSON pointer for each diagnostic, so
  one lookup serves all six stages without touching each AST node type; AST equality (`MotifTransform::operator==` is
  defaulted) and canonical JSON stay unchanged. Alternatives: a `SourceLocation` on every AST node (changes defaulted
  equality and every node type), or re-lexing the text at report time (fragile, needs the source in every stage).
- Decision: longest-prefix lookup. Rationale: a diagnostic about a part without its own recorded token falls back to the
  nearest enclosing part, never to an unrelated token.
- Decision: keep `mgl.motif.too_deep` where it is reported. Rationale: the seeded span is the use site in another
  statement; moving the report would change the diagnostic's meaning, not only its locator.
- Source: MG-735 census report and scoring rule (src/mgl/diagnostic_census.cpp, Q2 window).
