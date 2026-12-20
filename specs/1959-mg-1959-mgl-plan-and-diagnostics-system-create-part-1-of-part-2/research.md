# Research: MG-1959

## R1: How STYLE is carried

- Decision: mirror `GENRE` (MG-1396) at every place it appears: AST `Document.style` (optional string), parser
  (`'STYLE' , word`, once per document, duplicate = `mgl.parse.duplicate_statement`), JSON field `style`, canonical
  format right after GENRE, schema property, grammar production `style` and statement alternative, coverage row,
  compile metadata `mgl.style` and the unrealized note.
- Rationale: GENRE is the closest construct (a stated, recorded word that changes no note); copying its path keeps the
  readers consistent.
- Alternatives: a `GENRE x STYLE y` suffix (rejected: changes the GENRE production, a breaking class); free metadata
  key (rejected: the AC names STYLE).

## R2: Word rule and case

- Decision: 1-32 letters, digits or underscores, stored lower case; validated in the semantic step with the new code
  `mgl.sem.bad_style` (error).
- Rationale: matches brief words, which are compared lower case; the length bound keeps metadata small.

## R3: Brief reader

- Decision: move `briefGenre` from the anonymous namespace of src/cli/main.cpp to src/cli/brief_options.{h,cpp}
  (`mg::cli::briefGenre`), used by `analyze --brief` (unchanged output) and `mgl validate --brief`.
- Rationale: one reader, the same answer for both commands (FR-003).

## R4: Matching rule

- Decision: normalise the brief genre text to lower case; split on spaces, hyphens and underscores; a value matches
  when it equals the whole normalised text (separators turned to `_`) or one of its words. When the brief genre names a
  preset, GENRE must equal that preset id; STYLE matches the preset id or the brief text by the word rule.
- Rationale: R-IDEA-43939 (brief lofi: STYLE lofi passes, STYLE metal fails) and preset ids such as `lofi_hiphop`.

## R5: Revisions and corpus

- Decision: grammar revision 5 -> 6 (additive: production and alternative added; GENRE-like quoted word, not a reserved
  keyword), schema revision 7 -> 8; frozen copy `tests/r6/mgl/versions/grammar/mgl-1.r6.grammar.json`; a revision-8
  corpus document `r8-example-style.mgl` added to version 3's manifest (no recorded outcome changes, so no new corpus
  version).
- Rationale: rule 2 of the versioning contract and the checks `governance.r6_mgl_grammar_diff` and
  `core.r6_mgl_version_corpus`.

## R6: Where the brief comparison lives

- Decision: the comparison is a Qt-free core function `checkPlanAgainstBrief(Document, brief genre)` declared in
  include/midigenesis/mgl/semantic.h and defined in src/mgl/semantic.cpp; its codes use the semantic stage
  (`mgl.sem.brief_*`). The CLI only reads the brief file and passes the genre text.
- Rationale: the diagnostic registry requires every registered code to be emitted in src/mgl and every code to have a
  known stage; MCP or the studio can call the same function later.
