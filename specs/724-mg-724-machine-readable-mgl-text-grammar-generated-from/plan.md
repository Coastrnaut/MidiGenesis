# Implementation Plan: Machine-readable MGL text grammar generated from the parser

**Branch**: `feat/mg-724-mgl-grammar` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/724-mg-724-machine-readable-mgl-text-grammar-generated-from/spec.md`
(MG-724, R6-166, theme T28, kind build, cost offline).

## Summary

Publish the complete MGL version 1 text grammar (plan language, start symbol `document`, and the patch statement,
second start symbol `patch`) in two forms generated from one Qt-free production table in mg_core: ISO 14977-style EBNF
(`docs/mgl/grammar/mgl-1.ebnf`) and a JSON grammar (`midigenesis.mgl.grammar.v1`, `docs/mgl/grammar/mgl-1.grammar.json`)
with productions, terminals with lexical patterns, singleton and repeat limits, keyword list, the diagnostic codes each
production can raise, the semantic and lint codes that can follow, the AST node it builds, the grammar revision and the
table sha256. A JSON Schema of the grammar format (`docs/mgl/grammar/mgl-1.grammar.schema.json`) is generated from the
same module and the JSON grammar must validate against it with the existing mg_core subset validator. A conformance test
ties the table to the lexer and parser so the grammar cannot drift; a governance test keeps the committed files
byte-identical to the export; the MG-149 contract EBNF and `docs/mgl/grammar.md` point to the generated file.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), mg_core module `mgl`.

**Primary Dependencies**: existing mg_core only: MGL lexer (`keywords()`, `lex`), parser (`parseText`), `mg::Json`,
`mg::sha256Hex`, `mg::mgl::validateJsonSchema`. No new third-party code.

**Storage**: three committed generated text files under `docs/mgl/grammar/` (byte-exact, `-text` in `.gitattributes`).

**Testing**: CTest. Three test programs in the `mg_core_tests` runner (export check, conformance check, fresh check)
plus a CMake script driver for the CLI cases of `core.r6_mgl_grammar_export`.

**Target Platform**: Windows x64 (MSVC); the code is portable standard C++ (core-release proves the Qt boundary).

**Project Type**: library (mg_core) plus the existing `midigenesis` CLI.

**Performance Goals**: export of each form under 100 ms; the conformance test parses about 100 sentences plus 24 songs
in a few seconds.

**Constraints**: Qt-free core, no I/O in mg_core (export functions return strings; the CLI writes files), offline, zero
outbound connections, 0 USD, deterministic LF output.

**Scale/Scope**: about 45 productions, 7 token classes plus punctuation, 53 keywords.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; no new toolchain. |
| II Local-first, offline, deterministic core | Pass: mg_core code, no Qt, no I/O, no network; deterministic output pinned by sha256. |
| III Modular engines, safe integrations | Pass: no engine or provider change. |
| IV Verified MIDI correctness | Not affected (syntax only). |
| V Test-first, evidence-backed | Pass: three named tests written first (red phase recorded), evidence under `.autonomy/evidence/MG-724/`. |
| VI Honest, measurable quality | Pass: coverage counts reported from the lexer at run time; the 51 vs 53 keyword difference is recorded. |
| VII Provenance, privacy, license | Pass: grammar derived from this repository's own parser; no copied material; no user paths in outputs. |

Re-check after design: unchanged (no new dependency, no Qt in `src/mgl`, no new exit code).

## Design

### Production table (`src/mgl/grammar_export.cpp`, header `include/midigenesis/mgl/grammar_export.h`)

A static, ordered table of `GrammarProduction` records (name, kind `start|statement|item|operand|value`, right-hand
side in ISO 14977 notation, AST node or empty, parse diagnostic codes, follow-up semantic/lint codes, per-keyword limits,
wrapping context, sentences, note) and of `GrammarTerminal` records (class name, ECMAScript lexical pattern, length or
range limit, lexer diagnostic codes, examples). Notation in right-hand sides: `,` concatenation, `|` alternation,
`[ ]` option, `{ }` repetition, `( )` grouping, `;` terminates the rule in the EBNF text; reserved keywords and punctuation
in double quotes (`"TRACK"`, `"{"`), identifier values (enumerated words such as `'DROP2'`, the rest mark `'R'`) in
single quotes, token classes by name (`Integer`, `Decimal`, `Fraction`, `String`, `Identifier`, `Symbol`, `Keyword`).

The table sits next to the parser in the MGL module; the parser keeps its recursive-descent code (Clarification Q1).

Public API (names are internal; only the CLI command and file names are product-facing):

- `const std::vector<GrammarProduction>& grammarProductions();`
- `const std::vector<GrammarTerminal>& grammarTerminals();`
- `std::vector<std::string> grammarKeywords(const std::vector<GrammarProduction>&);` (double-quoted alphabetic terminals,
  sorted, unique)
- `Json mglGrammarJson();` and `std::string mglGrammarJsonText();` (dump(2) + "\n")
- `std::string mglGrammarEbnf();`
- `Json mglGrammarJsonSchema();` and `std::string mglGrammarSchemaText();`
- `std::string mglGrammarTableSha256();` (sha256 of the compact canonical dump of the grammar JSON without its
  `table_sha256` field)
- constants `kMglGrammarId = "midigenesis.mgl.grammar.v1"`, `kMglGrammarRevision = 1`.

### CLI (`src/cli/mgl_cli.cpp`, minimal edit)

`midigenesis mgl grammar [--json | --schema] [--out FILE]`: EBNF by default, JSON grammar with `--json`, its JSON Schema
with `--schema`; `--out` writes the bytes (existing `writeText`), nothing on stdout. Positional arguments, both `--json`
and `--schema`, or any other option: usage, exit 2 (`CliExit::Usage`). One usage line added. No new exit code.

### Conformance rules (test `core.r6_mgl_grammar_conformance`, `tests/r6/mgl/grammar/conformance_check.cpp`)

C1 every lexer keyword is a double-quoted terminal of some production (`missing keyword <K>`); C2 every double-quoted
alphabetic terminal is a lexer keyword and no single-quoted identifier value is a lexer keyword; C3 every production has
at least one sentence (`no sentence <name>`); C4 every sentence, substituted into its context, parses with 0 error
diagnostics (`sentence does not parse <name>: <code>`); C5 the sentences of a production together contain, as Keyword
tokens of the sentence text itself, every double-quoted keyword of its right-hand side (`keyword not exercised <name>
<K>`); C6 every non-terminal is defined and every non-start production is reachable from `document` or `patch`
(`undefined <name>`, `unreachable <name>`); C7 every AST node names a `struct` of `include/midigenesis/mgl/ast.h`; C8 every
diagnostic and follow-up code occurs as a string literal in `src/mgl/*.cpp`; C9 every terminal example lexes to one token
of that class and fully matches the class pattern; C10 the 24 R6-004 songs parse and every statement-leading keyword
they use is the first keyword of a statement production. A self-check runs C1, C3, C4, C5 and C6 on copies of the table with
one planted defect each and expects each to be detected. Output ends `r6_mgl_grammar_conformance: OK keywords n/n
productions p sentences s parsed s/s songs 24/24 planted 5/5`.

### Export test (`core.r6_mgl_grammar_export`)

Program `tests/r6/mgl/grammar/export_check.cpp`: each form exported twice is byte-identical, LF only, the EBNF header
names id, revision and sha256, the JSON carries the same sha256 and revision, the JSON grammar validates against the
grammar schema with 0 diagnostics, and a copy with one production's `ast` removed yields `mgl.jsonschema.required`.
Driver `tests/r6/mgl/grammar/export_cli.cmake`: runs the program, then the CLI default, `--json`, `--schema`, `--out FILE`
(file bytes equal stdout bytes of the same form; stdout empty), `--bogus`, a positional argument and `--json --schema`
(exit 2) and `--out` into a missing directory (exit 3). PASS line
`r6_mgl_grammar_export: OK`.

### Fresh test (`governance.r6_mgl_grammar_fresh`)

Program `tests/r6/mgl/grammar/fresh_check.cpp ROOT`: compares the three committed files byte-for-byte with the export
(`stale <file>: regenerate with midigenesis mgl grammar [--json|--schema] --out <file>`), checks the pointer to
`docs/mgl/grammar/mgl-1.ebnf` in `specs/149-mg-149-parser-and-ast/contracts/text-grammar.md` and `docs/mgl/grammar.md`,
and self-checks a planted one-byte difference and a missing pointer in memory. PASS line `r6_mgl_grammar_fresh: OK fresh
3/3 pointers 2/2 planted 2/2`.

### Files

- New: `include/midigenesis/mgl/grammar_export.h`, `src/mgl/grammar_export.cpp` (picked up by the module glob; re-run
  `cmake --preset windows-msvc`), `docs/mgl/grammar/mgl-1.ebnf`, `docs/mgl/grammar/mgl-1.grammar.json`,
  `docs/mgl/grammar/mgl-1.grammar.schema.json`, `tests/r6/mgl/grammar/{export_check.cpp,conformance_check.cpp,
  fresh_check.cpp,export_cli.cmake}`.
- Edited (small): `src/cli/mgl_cli.cpp` (subcommand + usage line), `tests/mgl/CMakeLists.txt` (one block registering the
  three tests), `.gitattributes` (`docs/mgl/grammar/* -text`), `docs/mgl/grammar.md` and `docs/mgl/README.md` (pointer and
  command line), `specs/149-mg-149-parser-and-ast/contracts/text-grammar.md` (superseded pointer at the top),
  `include/midigenesis/mgl/parser.h` (comment pointer).

### Data and fixtures

Sentences are part of the table (derived from the grammar, one or more per production); the R6-004 frozen songs
`tests/fixtures/r6/main/songs/*.mgl` (24) are read only.

### Evidence

`.autonomy/evidence/MG-724/<UTC>/`: red-phase log, count check, named-test log (the conformance log is the deliverable
evidence), full Release ctest log, each with command, exit code, log sha256 and revision (`summary.md`).

## Assumptions

- A1 The keyword target is the lexer's count at run time (53 at this revision); the plan text's "51 of 51" is recorded as a
  wording difference, not a scope change.
- A2 Context rules (once per document, once per block, nesting depth, numeric ranges) are carried as limits and codes, not
  as grammar rules (ISO 14977 cannot express them without blowing up the grammar).
- A3 The `patch` start symbol is the PATCH statement; it is also a `statement` alternative of `document`, matching the
  parser, which has one entry point. Patch sentences parse inside a minimal document context.
- A4 A sentence "exercises" a production when it parses inside its context and the production's sentences together use
  all its keywords (C5); alternatives made only of token classes or identifier values are covered by the sentence list
  but not proven per alternative.
- A5 Follow-up code lists are informative (codes that can follow); the semantic rules themselves stay in
  `docs/mgl/README.md` and the semantic checker (Clarification Q3).
- A6 No MCP tool is added; the grammar is reachable through the CLI and the committed files. A later feature may expose
  it as an MCP resource.
- A7 The three tests run in the `mg_core_tests` runner, so they exist in every preset including core-release.

## Known issues

- The performance goals (export under 100 ms, conformance in seconds) are informative; no test measures them
  (analyze A1, LOW).

## Project Structure

### Documentation (this feature)

```text
specs/724-mg-724-machine-readable-mgl-text-grammar-generated-from/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/grammar-format.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/grammar_export.h
src/mgl/grammar_export.cpp
src/cli/mgl_cli.cpp                (edit)
docs/mgl/grammar/                  (generated, committed)
tests/r6/mgl/grammar/              (test programs and CLI driver)
tests/mgl/CMakeLists.txt           (registration block)
```

**Structure Decision**: single project; new code in the existing `mgl` module of mg_core and the existing CLI.

## Complexity Tracking

No constitution violation; nothing to justify.
