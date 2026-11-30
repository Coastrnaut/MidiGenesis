# Research: MG-156 Canonical formatter

## R-156-1 Canonical printing strategy
- **Decision**: print from the AST (not from tokens) in one fixed layout, verified by parse(format(x)) = x over fixtures and generated ASTs.
- **Rationale**: an AST printer is the standard way to obtain a canonical form (cf. gofmt/rustfmt-style "one true format"); round-tripping against the parser is the strongest available oracle and the acceptance criterion.
- **Alternatives**: token-preserving reformatter (keeps comments, rejected: comments are not part of the plan; much larger surface).

## R-156-2 Number spelling
- **Decision**: shortest round-trip decimal in fixed notation (`std::to_chars` with `chars_format::fixed`), refusing values needing more digits than the lexer accepts.
- **Rationale**: the shortest round-trip property (Steele & White / Ryu-style shortest output, as specified for `std::to_chars` in C++17) guarantees the parser reads back the identical double; exponent notation is not part of the MGL lexical grammar.

## R-156-3 Comments policy
- **Decision**: comments are trivia, dropped by the canonical form and counted in a note.
- **Rationale**: MGL is a plan language whose canonical interchange is JSON (no comments); keeping comments would require a concrete syntax tree. Reporting the count avoids silent loss.

## R-156-4 Version migration
- **Decision**: version detection + registry of single-step migrations; the only historical predecessor is the round-1 song-plan JSON (`ai::SongPlan`, MG-061), treated as version 0; newer/unknown versions refused.
- **Rationale**: explicit, testable steps; no fabricated history; mirrors the existing score migration (`migrateCompositionJson`, v0 → v1).

Provenance: standard compiler/formatter techniques; no novel technique claimed; no external code or data.
