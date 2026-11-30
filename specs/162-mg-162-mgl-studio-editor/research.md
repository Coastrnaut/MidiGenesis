# Research: MG-162 MGL studio editor

## R-162-1 Highlighting source of truth
- **Decision**: classify each line with the core lexer (`lex`) plus the lexer's own comment rules; carry the "inside block
  comment" state between lines (QSyntaxHighlighter block state).
- **Rationale**: one grammar (FR-004); Qt's `QSyntaxHighlighter::highlightBlock` is line-based and supports an integer state
  per block (Qt 6 documentation, "QSyntaxHighlighter Class").
- **Alternatives**: regular expressions in the GUI (second grammar, drifts from the lexer) — rejected.

## R-162-2 Completion
- **Decision**: core `completeAt(text, byteOffset)` lexes the prefix (errors tolerated), finds the word being typed and the
  context from the previous tokens and the enclosing block keyword; names come from declaration statements found by lexing
  the whole text, engines from `GeneratorRegistry::builtin().list()`, instruments from `theory::instruments()`, roles from
  `roleName`. Case-insensitive prefix filter, sorted, unique, at most 200 items.
- **Rationale**: works on incomplete text (a parse would fail); Qt-free and unit-testable.
- **Alternatives**: completion from the last successful AST only — rejected (stale while typing).

## R-162-3 Reversible apply
- **Decision**: `StudioDocument::apply(label, op)` with op replacing the composition by the compile result; undo/redo use the
  existing `UndoHistory` snapshots (exact).
- **Rationale**: existing tested mechanism (MG-107/MG-113); one step per apply.
- **Locks**: when the composition holds any lock, compile with `CompileOptions::base` so the MG-157 compiler keeps locks exactly
  or refuses (`mgl.compile.locked_*`, `timeline_mismatch`); otherwise replace (nothing locked to protect).

## R-162-4 Stale preview
- **Decision**: record `revisionOf(Project{plan, composition})` (MG-159) at preview; Apply recomputes and refuses on mismatch
  with `mgl.editor.stale_preview` (new GUI-level code, documented in the contract).
- **Rationale**: optimistic concurrency, same as transactions.

## R-162-5 Debounce
- **Decision**: single-shot `QTimer` 400 ms restarted on each edit; check runs synchronously on the GUI thread (input bounded
  to 1 MiB by the lexer, no generation).

Sources: Qt 6 documentation (QSyntaxHighlighter, QCompleter, QPlainTextEdit) — official API reference; no external code copied.
Provenance: standard editor techniques (lexer highlighting, prefix completion, undo stacks); nothing novel claimed.
