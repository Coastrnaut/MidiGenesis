# Feature Specification: MG-164 MGL coverage

**Feature Branch**: `worktree-agent-aa9a42e42997b4240` (spec directory `164-mg-164-mgl-coverage`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-164 MGL coverage: Implement at least 100 meaningful constructs/fields only where useful, with documented semantics. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Coverage matrix and conformance tests; no aliases counted. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What is one counted construct, and what is an alias? → A: A construct has one canonical identity: its JSON pointer
  pattern (with `*` for array indexes and free keys), plus `=value` for an enumerated value or a notation variant. An
  enumerated field contributes its values (the field itself is not counted). Track roles are enumerated values (13).
  Aliases are other spellings of the same identity (text vs JSON, case, optional keywords, shorthands, defaults) and are
  listed on that entry only. A test rejects duplicate identities and duplicate ids.
- Q: How are realization classes decided and proven? → A: compiled = changes the compiled score (asserted on the score);
  validated = no score effect of its own but semantic rules with documented diagnostics (asserted by a misuse case);
  recorded = kept in the plan and reported by the compiler as `mgl.compile.unrealized` (asserted by that note at the entry's
  path). Only compiled and validated entries are counted.
- Q: How exactly does DENSITY thin notes? → A: For each engine cell (track × section) with effective density d (override,
  else track, else 1), the generated notes in (start, pitch, duration, velocity) order are kept when
  `floor((i + 1) * d) > floor(i * d)` for index i, an evenly spread deterministic selection independent of the seed; d = 1
  keeps all, d = 0 keeps none. Applied before locked base notes are merged, so locks and retained notes are untouched; theme
  tiling and patches are never thinned. The `mgl.compile.unrealized` notes for DENSITY are removed; preview estimates stay
  upper bounds.
- Q: How does a track play a phrase? → A: `THEME <name>` on an engine-less track may name a theme or a phrase (one
  namespace); the resolved phrase notes are tiled exactly like theme notes (velocity 90, from each active section start, cut
  at the section end) with source-map origin `phrase:<name>`. Phrases played by a track no longer receive the "not placed"
  note. Semantic validation accepts phrase names for track themes; THEME with an ENGINE keeps its existing note. Preview counts
  phrase notes like theme notes. `replace_motif` re-tiles tracks whose phrase references the replaced theme.
- Q: Where do the matrix and conformance live? → A: Core `constructCatalog()` / `coverageMatrix()`
  (`include/midigenesis/mgl/coverage.h`), CLI `midigenesis mgl coverage [--out FILE]`, checked-in docs/mgl/coverage-matrix.md
  drift-checked by CTest, conformance suite tests/unit/test_mgl_coverage.cpp with one case per catalog id (a test fails for any
  id without a case and any case without an id). The MG-163 model reference is updated to list phrases on tracks and DENSITY as
  realized (its pinned hash changes; the schema is unchanged).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know exactly what the language covers (Priority: P1)

A composer, a reviewer or an assistant integration needs one authoritative list of the language's constructs: every
statement, field, enumerated value and value notation, its text and JSON form, what it does when compiled, whether it
changes the score, is only validated, or is merely recorded as intent, and which feature introduced it. Alternative
spellings of the same construct are listed but not counted.

**Why this priority**: Without an honest matrix, "100 constructs" is unverifiable and users cannot tell which constructs
actually change the music.

**Independent Test**: Generate the matrix; check it has at least 100 counted entries, unique identities, no alias counted,
documented semantics on every row, and that every schema field (MG-163) is represented.

**Acceptance Scenarios**:

1. **Given** the catalog, **When** counted, **Then** at least 100 entries that compile or are semantically validated
   exist, each with non-empty semantics and a unique canonical identity.
2. **Given** an alias (lowercase enum word in text, optional `BPM`, tuplet shorthand `t`, `LOCK BAR n`, `CLEAR` without
   target, `FOLLOW HARMONY` without a name), **Then** it appears only as an alias of its construct and is not counted.

---

### User Story 2 - Conformance: every construct does what the matrix says (Priority: P1)

Every catalog entry has an automated conformance case: a minimal plan using the construct that loads, round-trips through
the canonical formatter, previews and compiles; entries marked "compiled" show their effect on the score, entries marked
"recorded" are reported by the compiler as not realized, and entries marked "validated" produce their documented
diagnostic when misused.

**Why this priority**: The matrix is only trustworthy when each row is exercised.

**Independent Test**: Run the conformance suite; every catalog id has exactly one case and all pass.

---

### User Story 3 - Fill useful gaps (Priority: P1)

Where a construct is declared but unusable, make it useful without changing earlier results: phrases can be played by
engine-less tracks (`THEME <phrase>`), and arrangement density (`DENSITY`, per track and per section override) thins
engine-generated notes deterministically.

**Why this priority**: The scope asks to implement constructs "only where useful"; these two were recorded-only although
plans and the model reference already invite their use.

**Independent Test**: A plan whose track plays a phrase compiles to the phrase's notes tiled over the track's sections; a
plan with density 0.5 keeps about half of the engine notes of the same plan without density, deterministically; historical
compile fixtures produce identical output.

### Edge Cases

- Density 0 (no engine notes), density 1 (unchanged), density on theme or patch material (unaffected), locked or retained
  base notes (never removed).
- A track theme naming both nothing and a phrase/theme collision (themes and phrases share one namespace).
- Phrases containing rests only (silence, no notes).
- Transactions that replace a theme used inside a phrase played by a track (the track is re-tiled).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST provide a construct catalog with, per entry: stable id, kind (statement, field, value,
  notation), canonical text and JSON form, semantics, realization (compiled, validated, recorded), introducing feature and
  aliases.
- **FR-002**: At least 100 entries MUST be counted; counted entries are those realized (compiled) or semantically validated;
  recorded-only entries are documented but not counted; aliases are never counted; enumerated fields contribute their values
  only.
- **FR-003**: Every catalog entry MUST have a conformance case that passes; compiled entries assert a score effect, recorded
  entries assert the compiler's not-realized note, validated entries assert the documented diagnostic.
- **FR-004**: The catalog MUST cover every field of the MG-163 schema.
- **FR-005**: The product MUST generate a Markdown coverage matrix; the checked-in copy MUST match the generated one.
- **FR-006**: Engine-less tracks MUST be able to play a phrase by name (`THEME <phrase>`), tiled from each active section
  start like a theme; transactions replacing a theme MUST re-tile tracks whose phrase uses it.
- **FR-007**: Track and override DENSITY MUST thin engine-generated notes of a cell deterministically (density 1 keeps all,
  0 keeps none); theme, patch, locked and retained notes MUST NOT be affected.
- **FR-008**: Plans that do not use these constructs MUST compile to byte-identical results as before (historical fixtures
  and oracles unchanged).
- **FR-009**: No new syntax; the language core remains free of GUI dependencies and network access.

### Key Entities

- **Construct**: id, kind, text, JSON, semantics, realization, since, aliases.
- **Conformance case**: construct id, plan, expectation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: ≥ 100 counted constructs; 0 aliases counted; 100% of entries with semantics.
- **SC-002**: 100% of catalog entries have a passing conformance case.
- **SC-003**: Historical MGL compile oracles and all existing tests pass unchanged.
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds.

## Non-goals

- No new keywords or JSON fields; no realization of VARIATION, DEVELOPMENT, VOICING, FOLLOW or energy ramps in this feature
  (they would change historical compile outputs); they are documented as recorded intent.

## Assumptions

- Builds on MG-147..MG-163; DENSITY realization changes output only for plans that set DENSITY (no historical oracle
  pins such a plan's notes; this is reported as a behaviour change of MG-157 output for those plans).
