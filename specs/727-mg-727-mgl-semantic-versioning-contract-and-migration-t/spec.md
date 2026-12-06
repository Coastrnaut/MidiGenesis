# Feature Specification: MGL semantic versioning contract and migration test corpus

**Feature Branch**: `feat/mg-691-album-export-commands` (feature group of slot 8)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-727 (R6-171), theme T28 (MGL language robustness and formal semantics); informs paper reasons C09-R4,
C20-R4, C03-R4 (inventory.md; moves no claim reason). Spec Kit prompts: docs/lab/round6/prompts.md#r6-171.
Predecessors MG-724 (R6-166 grammar export), MG-651, MG-652 (all pass). Kind: build (tests, test data and docs only;
no product behaviour change). Basis: Raemaekers, van Deursen & Visser 2017, "Semantic versioning and impact of breaking
changes in the Maven repository", doi:10.1016/j.jss.2016.04.008 (breaking changes hidden in minor releases are common
when a version policy is stated but not checked).

## Clarifications

### Session 2026-12-06

- Q: Where do old documents come from? → A: Examples and fixtures at the commits that introduced schema revisions 1-3
  (git history, read-only), copied into the corpus with their commit id (FR-002, Assumptions).
- Q: SMF identity across builds? → A: Same-build identity is required; cross-build identity is E01's question (FR-003,
  Assumptions).
- Q: Version bump policy enforcement? → A: A governance test fails when the grammar JSON changes without the matching
  revision bump (FR-007).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Old plans keep their outcome (Priority: P1)

An experiment runner or an agent stored MGL plans written for an earlier schema revision (or a round-1 JSON song plan).
On the current build each stored plan gives the outcome recorded for it: it is accepted and compiles to the recorded
MIDI file, or it is converted by a named migration, or it is refused with the recorded diagnostic code.

**Why this priority**: recorded plans are evidence; a plan that silently changes meaning breaks re-execution (C20-R4,
C09-R4).

**Independent Test**: run the version corpus check on the current build; every corpus document is compared with its
recorded outcome.

**Acceptance Scenarios**:

1. **Given** the frozen corpus (documents for schema revisions 1, 2, 3, the current revision, round-1 legacy JSON and
   refused future versions), **When** the corpus check runs, **Then** every document gives its recorded outcome:
   accepted documents compile to the recorded MIDI fingerprint, migrated documents name the recorded migration steps
   and notes, refused documents report the recorded diagnostic code.
2. **Given** a corpus whose recorded MIDI fingerprint, migration step list or refusal code for one document is changed
   (planted), **When** the check runs, **Then** it fails and names that document and the field that differs.
3. **Given** a corpus document file whose bytes differ from the recorded file fingerprint, **When** the check runs,
   **Then** it fails (the corpus is frozen).
4. **Given** the current schema revision has no corpus documents, **When** the check runs, **Then** it fails (a revision
   bump must add corpus documents for the new revision).

---

### User Story 2 - Grammar changes are classified and need a revision bump (Priority: P1)

A maintainer changes the published MGL grammar. A governance check compares the grammar with the frozen copy recorded
for its revision and classifies every change as additive (new production, alternative, enumerated value, punctuation,
terminal or start symbol), breaking (anything removed, narrowed or reinterpreted, including a newly reserved keyword)
or editorial (notes, examples, diagnostic code lists). A structural change without a revision bump fails.

**Why this priority**: the versioning contract is only true if it is checked (basis study).

**Independent Test**: run the grammar diff check on the repository and its planted self-test cases.

**Acceptance Scenarios**:

1. **Given** a test grammar with one enumerated value removed, **When** it is compared with the original, **Then** the
   change is classified breaking.
2. **Given** a test grammar with one production added, **When** compared, **Then** the change is classified additive.
3. **Given** a test grammar whose only change is a production note or example, **When** compared, **Then** the change
   is editorial and the check passes without a revision bump.
4. **Given** the committed grammar differs structurally from the frozen copy of its revision, **When** the check runs,
   **Then** it fails with "changed without a revision bump" and lists the classified changes.
5. **Given** a recorded revision whose classification differs from the computed one, or a breaking change recorded
   under the same language major version, **When** the check runs, **Then** it fails.
6. **Given** two grammar files named on the command line, **When** the diff command runs, **Then** it prints each
   classified change and the overall classification.

---

### User Story 3 - No silent migration (Priority: P1)

Every migration of an older document is visible: the migration registry forms one unbroken chain from the round-1 plan
format to the current version, every migrated corpus document reports the applied step names and its migration notes,
and a corpus entry that migrates without recording its steps is refused by the check.

**Why this priority**: an unrecorded conversion is indistinguishable from a change of meaning.

**Independent Test**: run the migration registry check.

**Acceptance Scenarios**:

1. **Given** the built-in registry, **When** the check runs, **Then** its steps convert version 0 to the current major
   version one step at a time, with unique names, each named in the versioning contract document.
2. **Given** every corpus document that is migrated, **When** the check runs, **Then** the applied step list is
   non-empty, equals the recorded list, and the number of applied steps equals the version distance.
3. **Given** a planted corpus entry that migrates but records no steps, **When** the check runs, **Then** it fails as a
   silent migration.
4. **Given** a planted registry with a gap or a document of a newer version, **When** migrated, **Then** the document is
   refused (no path, newer version) and never passed through unchanged.

### Edge Cases

- A historical document that now carries a new warning keeps its outcome (only error-severity codes are recorded).
- A document refused on the current build without a migration is a recorded breaking outcome and must be listed in
  the contract document's known-breaks table; none is expected.
- JSON documents at version 1 are accepted as is (no migration); legacy round-1 plans always migrate.
- A future header (`MGL 2`) or JSON `mgl_version` 2 is refused, never guessed.
- Diagnostic code lists, notes and example sentences in the grammar change freely (editorial).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A versioning contract document (docs/mgl/grammar/versioning.md) MUST define: the header integer is the
  major version; the schema and grammar revisions are minor (additive only); any change that refuses or reinterprets a
  previously valid document is major and needs a migration step in the registry; the classification rules of FR-006;
  the registry steps; the corpus and its update procedure.
- **FR-002**: A frozen corpus (tests/r6/mgl/versions/) MUST hold documents for schema revisions 1, 2, 3 and the current
  revision, round-1 legacy JSON plans, MGL 1 JSON and refused future versions; each document's bytes are copied
  unchanged from its source and recorded with source commit, source path, origin kind and file SHA-256.
- **FR-003**: Each corpus entry MUST record its expected outcome: accepted (error codes none, MIDI SHA-256 of the
  compiled plan at seed 1, written with the current default MIDI export version 3), migrated (from version, applied step names, note codes with counts,
  then the accepted fields), or refused (the diagnostic code).
- **FR-004**: The named test `core.r6_mgl_version_corpus` MUST compare every corpus document with its recorded outcome
  through the existing parser, migration and compiler, check file fingerprints, require at least one document per
  revision 1..current, and detect the planted differences of US1. A document of revision 1..current that is refused
  on the current build passes only when the contract document's known-breaks table lists its id; otherwise the test
  fails (a silent break).
- **FR-005**: The named test `core.r6_mgl_migration_registry` MUST check the registry chain, the step names in the
  contract document, the applied steps of every migrated corpus entry, and the planted cases of US3.
- **FR-006**: The grammar diff (a repository check subcommand, `mgl-grammar-diff`) MUST classify changes between two
  grammar files: removed productions, alternatives, enumerated values, keywords, punctuation, terminals or start symbols
  are breaking; changed terminal patterns, production kinds and added or tightened limits are breaking; added keywords
  are breaking (they reserve a word); added productions, alternatives, enumerated values, punctuation, terminals and
  start symbols and alternatives extended only by optional or repeated groups are additive; notes, examples, sentences,
  contexts, diagnostic codes and AST names are editorial.
- **FR-007**: The named test `governance.r6_mgl_grammar_diff` MUST fail when the committed grammar differs structurally
  from the frozen copy recorded for its grammar revision (the grammar file's own `revision` field, separate from
  the schema revision checked by FR-004), when the current revision has no frozen copy, when a recorded
  classification differs from the computed one, or when a breaking change keeps the language major version; its planted
  self-test cases (removed enumerated value breaking, added production additive, editorial change, change without a
  bump) MUST all be detected.
- **FR-008**: The feature MUST NOT change product behaviour (no change under src/ or include/); it is offline only,
  0 USD, no provider.

### Key Entities

- **Corpus entry**: id, revision label (1, 2, 3, current, legacy, future), origin (git commit and path, or synthetic),
  form (text or JSON), file and file SHA-256, seed, expected outcome.
- **Grammar revision record**: revision number, frozen copy path and SHA-256, source commit, recorded classification
  against the previous revision (initial, additive, breaking).
- **Classified change**: class (additive, breaking, editorial), location (production, terminal, keyword, punctuation,
  start), description.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of corpus documents give their recorded outcome on the current build; the corpus covers every
  schema revision from 1 to the current one plus legacy and future-version documents (at least 12 documents).
- **SC-002**: 100% of planted grammar changes are classified as recorded (removed enumerated value breaking, added
  production additive, note change editorial) and a structural change without a bump fails.
- **SC-003**: 100% of migrated corpus documents report their applied steps; 0 silent migrations; planted silent entry
  detected.
- **SC-004**: The three named tests pass; logs are kept under `.autonomy/evidence/MG-727/`.

## Assumptions

- Old documents come from the repository history at the commits that introduced schema revisions 1 (e45221709),
  2 (d18cb523e, MG-617) and 3 (0d10e3065, MG-620), read only; where those commits added a construct only as a
  documentation example, the corpus holds a short plan built around that example and marks its origin as such.
- Same-build MIDI identity is required; identity across builds is experiment E01's question.
- Offline only, zero outbound connections, 0 USD.
- The grammar file has one revision today (1); the schema revision (3) is tracked separately by the schema module.
