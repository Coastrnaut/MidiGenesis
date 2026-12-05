# Feature Specification: Machine-readable MGL text grammar generated from the parser

**Feature Branch**: `feat/mg-724-mgl-grammar`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-724 (R6-166) Machine-readable MGL text grammar generated from the parser. Why: theme T28
(MGL language robustness and formal semantics); informs paper reasons C01-R2, C05-R3, C03-R3 (inventory.md; moves no
claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: an
agent or person can read one complete, generated MGL grammar that matches what the parser accepts. Acceptance: keyword
coverage 51 of 51 (today 31 of 51 in the MG-149 EBNF); one parsing sentence per production; the generated files are
byte-identical to the committed ones (stale check); the JSON grammar validates against its own schema; tests named here
pass. Failure that must be detectable: a keyword the lexer accepts is missing from the grammar, or a production has no
parsing sentence."

## Context

MGL is the plan language that people, in-app models (Claude, local Qwen) and Claude Code over MCP/CLI write to describe a
song. Its only formal grammar today is the MG-149 contract, written by hand before later language additions; it names
only part of the reserved keywords, and the hand-written reference page `docs/mgl/grammar.md` is prose plus EBNF
fragments that no program reads. An agent that wants to generate or check plans, and an experiment runner that wants to
derive test sentences (grammar-based test generation, Hanford 1970; Purdom 1972; grammar-based whitebox fuzzing,
Godefroid, Kiezun & Levin 2008; grammar-aware fuzzing, Aschermann et al. 2019), needs one complete grammar that is known
to agree with what the parser actually accepts. This feature publishes that grammar in a human-readable and a
machine-readable form, both generated from one table, and adds tests that fail when the grammar and the parser drift.

Keyword count: the lexer of this revision reserves **53** keywords (the plan text's "51 of 51" counted an earlier lexer).
The acceptance target is "every keyword the lexer reserves", which is 53 of 53 at this revision; the count is taken from
the lexer at test time, never hard-coded as the target.

## Clarifications

### Session 2026-12-05

- Q: Is the grammar hand-written or generated? → A: Generated from one table in the Qt-free core; the parser keeps its
  recursive-descent code and the conformance test checks the two agree (FR-001, FR-006..FR-008, FR-011).
- Q: Is the patch language included? → A: Yes, as a second start symbol `patch`, so PATCH, NOTE, LOCK and similar keywords
  are covered (User Story 1, FR-001).
- Q: Are semantic rules part of the grammar? → A: No; each production lists the semantic and lint codes that can follow,
  with a pointer to `docs/mgl/README.md` (FR-003, Assumptions).
- Q: Which formats serve agents? → A: EBNF for reading, JSON for tools; both carry the grammar revision and the table
  sha256 (FR-002, FR-003).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections,
  0 USD (FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read one complete generated grammar (Priority: P1)

A person or an agent asks MidiGenesis for the MGL version 1 text grammar and receives it either as EBNF text for reading
or as JSON for tools. The grammar covers the plan language (start symbol `document`) and the patch statement (second
start symbol `patch`), names every reserved keyword, and for each production says which AST node it builds, which parse
diagnostics it can raise and which semantic and lint codes can follow (with a pointer to `docs/mgl/README.md`).

**Why this priority**: this is the deliverable; without it nothing else in the feature has value.

**Independent Test**: `core.r6_mgl_grammar_export` runs the export twice in each form and inspects the result.

**Acceptance Scenarios**:

1. **Given** the built CLI, **When** `midigenesis mgl grammar` runs, **Then** it prints the EBNF grammar, exits 0, and the
   text starts with a header naming the grammar id `midigenesis.mgl.grammar.v1`, its revision and its table sha256.
2. **Given** the built CLI, **When** `midigenesis mgl grammar --json` runs, **Then** it prints the JSON grammar
   (productions, terminals with lexical patterns, singleton and repeat limits, keyword list, diagnostic codes per
   production, AST node per production, revision and sha256) and exits 0.
3. **Given** the same build, **When** either form is exported twice, **Then** both outputs are byte-identical (LF line
   ends, deterministic order).
4. **Given** the JSON grammar, **When** it is checked against the published JSON Schema of the grammar format
   (`midigenesis mgl grammar --schema`), **Then** validation reports 0 diagnostics.
5. **Given** a JSON grammar with a production that lacks its `ast` field (negative case), **When** it is checked against
   the grammar schema, **Then** validation reports at least one `mgl.jsonschema.required` diagnostic.
6. **Given** an unknown option or a positional argument (`midigenesis mgl grammar --bogus`), **When** the command runs,
   **Then** it prints usage and exits 2 (the existing usage exit code; no new exit code).
7. **Given** `--out FILE`, **When** the command runs, **Then** the same bytes are written to FILE and nothing is printed to
   standard output.

---

### User Story 2 - The grammar provably agrees with the lexer and parser (Priority: P1)

A maintainer changes the lexer or parser. A conformance test ties the grammar table to the lexer and parser so that the
grammar cannot silently drift: every keyword the lexer reserves appears in a production; every term written as a
keyword in the grammar is a lexer keyword; every production has at least one sentence that parses without error
diagnostics; and the sentences of each production together use every keyword that production names.

**Why this priority**: a grammar that does not match the parser is worse than none; this is the feature's
detectable-failure line.

**Independent Test**: `core.r6_mgl_grammar_conformance` runs over the table, the lexer keyword list, the parser and the
R6-004 frozen songs.

**Acceptance Scenarios**:

1. **Given** the lexer keyword list (53 at this revision), **When** the conformance test runs, **Then** it reports
   `keywords <n>/<n>` with n equal to the lexer's keyword count and passes.
2. **Given** the production table, **When** the conformance test runs, **Then** every production has at least one
   sentence, every sentence parses with 0 error diagnostics, and the test reports `productions <p> sentences <s>
   parsed <s>/<s>`.
3. **Given** a production whose sentences together never use one of its keywords, **When** the test runs, **Then** it
   fails naming the production and the keyword.
4. **Given** a grammar table in which one lexer keyword is missing (planted defect in the test's self-check), **When** the
   coverage check runs, **Then** it fails naming the keyword (`missing keyword <K>`).
5. **Given** a production with no sentence (planted defect), **When** the check runs, **Then** it fails naming the
   production (`no sentence <name>`).
6. **Given** a planted sentence that does not parse, **When** the check runs, **Then** it fails naming the production and
   the first parse diagnostic code.
7. **Given** the table, **When** the test runs, **Then** every non-terminal used in a right-hand side is defined, every
   production except the two start symbols is reachable from a start symbol, every listed AST node names a type of the
   MGL AST, and every listed diagnostic code is a code the MGL module can emit; a planted dangling reference fails.
8. **Given** the 24 R6-004 frozen songs (`tests/fixtures/r6/main/songs/*.mgl`), **When** the test runs, **Then** every song
   parses and every statement-leading keyword it uses is the first keyword of a statement production of the grammar.

---

### User Story 3 - Committed grammar files never go stale (Priority: P2)

Readers without a build (and the MCP resource readers) use the committed files `docs/mgl/grammar/mgl-1.ebnf`,
`docs/mgl/grammar/mgl-1.grammar.json` and `docs/mgl/grammar/mgl-1.grammar.schema.json`. A governance test fails when any of
them differs by one byte from what the current build generates, and the superseded MG-149 contract EBNF and the
hand-written reference page point to the generated files.

**Why this priority**: keeps the published artefact trustworthy; depends on Story 1.

**Independent Test**: `governance.r6_mgl_grammar_fresh` compares the committed files with the export.

**Acceptance Scenarios**:

1. **Given** committed files equal to the export, **When** `governance.r6_mgl_grammar_fresh` runs, **Then** it reports
   `fresh 3/3` and passes.
2. **Given** a committed file that differs by one byte (planted in a scratch copy by the test's self-check), **When** the
   check runs, **Then** it fails naming the stale file and the regeneration command.
3. **Given** the MG-149 contract `specs/149-mg-149-parser-and-ast/contracts/text-grammar.md` and `docs/mgl/grammar.md`,
   **When** the check runs, **Then** both contain a pointer to `docs/mgl/grammar/mgl-1.ebnf`; a missing pointer fails.

### Edge Cases

- A keyword that is also allowed as a name (the grammar lets a keyword stand where a name is expected): the grammar shows
  `name = Identifier | Keyword`, and the keyword still counts as covered only where it is written as a keyword terminal.
- Enumerated values (`VERSE`, `DROP2`, `SNAP`, the rest mark `R`) are identifiers, not keywords: the grammar marks them
  as identifier values so they are not mistaken for reserved words, and the coverage check refuses a reserved keyword
  marked as an identifier value.
- Context rules the grammar cannot express (each item at most once, `COMPOSITION`/`PPQ`/`PICKUP`/`KEY` once per
  document, nesting depth 8, number ranges) are listed per production as singleton/repeat limits and diagnostic codes,
  not encoded as grammar rules.
- Line ends: the committed files are stored byte-exact (no end-of-line conversion on checkout), so a Windows checkout
  does not make the stale check fail.
- Sentences of the patch start symbol and of item productions are parsed inside a minimal wrapping document recorded in
  the table, so every sentence is a complete MGL text when parsed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST hold one production table for MGL version 1 (plan language with start symbol `document` and
  the patch statement with start symbol `patch`) in the Qt-free core, from which both published forms are generated.
  `patch` is also one alternative of `statement` inside `document` (the parser has one entry point), so a PATCH statement
  is valid both alone as a start symbol and inside a plan.
- **FR-002**: The system MUST generate an ISO 14977-style EBNF text with a header carrying the grammar id
  `midigenesis.mgl.grammar.v1`, the revision, the table sha256 and the quoting convention (keyword terminals in double
  quotes, identifier values in single quotes).
- **FR-003**: The system MUST generate a JSON grammar with: grammar id, revision, table sha256, start symbols,
  productions (name, right-hand side, kind, AST node, parse diagnostic codes, follow-up semantic and lint codes,
  singleton or repeat limit, sentences and wrapping context), terminals with lexical patterns, keyword list and a
  reference to `docs/mgl/README.md`.
- **FR-004**: The system MUST publish a JSON Schema for the grammar format and the JSON grammar MUST validate against it
  with 0 diagnostics.
- **FR-005**: `midigenesis mgl grammar [--json | --schema] [--out FILE]` MUST print or write the EBNF (default), the JSON
  grammar or its schema; `--json` together with `--schema`, any other option or a positional argument MUST exit 2 with
  usage; a file that cannot be written with `--out` MUST exit 3 (existing I/O code). No new exit code. The command reads
  no input and its result is the printed or written text; the checks report plain pass/fail lines of their CTest
  programs. No studio JSON envelope or `result.outcome` value is involved or changed.
- **FR-006**: Every keyword the lexer reserves MUST appear as a keyword terminal in at least one production, and every
  keyword terminal in the table MUST be a lexer keyword.
- **FR-007**: Every production MUST have at least one sentence; every sentence MUST parse with 0 error diagnostics; the
  sentences of a production MUST together use every keyword terminal of that production.
- **FR-008**: Every non-terminal MUST be defined, every non-start production MUST be reachable, every AST node MUST name an
  MGL AST type and every diagnostic code MUST be one the MGL module can emit.
- **FR-009**: The export MUST be deterministic (byte-identical across calls) and use LF line ends.
- **FR-010**: The committed files under `docs/mgl/grammar/` MUST be byte-identical to the export; a stale file MUST fail
  `governance.r6_mgl_grammar_fresh` naming the file and the regeneration command.
- **FR-011**: The MG-149 contract EBNF and `docs/mgl/grammar.md` MUST point to the generated grammar as the authoritative
  grammar; the parser keeps its recursive-descent code unchanged in behaviour.
- **FR-012**: The checks MUST include planted-defect self-checks for missing keyword, production without sentence,
  non-parsing sentence, keyword not exercised by a production's sentences, dangling non-terminal, stale file and missing
  superseded pointer (seven defects), each detected.
- **FR-013**: The feature MUST work offline with zero outbound connections and 0 USD; no provider is contacted, no
  credentials or user paths appear in any output or evidence.

### Key Entities

- **Production**: a named grammar rule with right-hand side, kind (start, statement, item, operand), AST node, diagnostic
  codes, limits and sentences.
- **Terminal**: a lexical token class (Integer, Decimal, Fraction, String, Identifier, Symbol, punctuation) with its
  lexical pattern and limits.
- **Sentence**: a short MGL text that exercises a production, parsed inside its wrapping context.
- **Grammar revision and table sha256**: version marker and content hash carried by both forms.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Keyword coverage equals the lexer's keyword count: 53 of 53 at this revision (MG-149 contract today: 31).
- **SC-002**: 100 % of productions have at least one sentence, and 100 % of sentences parse with 0 errors.
- **SC-003**: The three committed grammar files are byte-identical to the export (`fresh 3/3`).
- **SC-004**: The JSON grammar validates against its schema with 0 diagnostics; the planted negative case yields at least
  one diagnostic.
- **SC-005**: All seven planted defects of FR-012 are detected.
- **SC-006**: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_grammar_export|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)"`
  lists 3 tests and all pass; evidence logs are written under `.autonomy/evidence/MG-724/`.

## Assumptions

- The grammar describes syntax only; semantic rules stay in the semantic checker and lint and are referenced by code.
- R6-004 frozen songs are read only; they are not modified.
- The MCP and studio surfaces do not need a new tool in this feature; agents read the CLI output or the committed files.
- Predecessors R6-001, R6-004, R6-249 and R6-250 are merged on main (fixture set, bootstrap, test-area rules).
- Out of scope (preamble P2): Debug builds, provider calls, edits to docs/lab/paper/, ledger and owner-review writes.
