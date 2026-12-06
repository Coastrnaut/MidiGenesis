# Feature Specification: MGL formatter keeps override themes named with a keyword

**Feature Branch**: `feat/mg-763-768-auto-cli-mglfix`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-880 (engineering amendment followups1206, no research id). Product bug found by the MG-734 round-trip property suite: an IN-section override that names a theme with an MGL keyword (`BEAT`, `BPM`, `LENGTH`) parses, but `mgl format` refuses it with `mgl.fmt.unrepresentable`, so the 7 generated inputs fail properties P1, P2 and P4. The formatter writes such a theme name in a form the parser reads back to the same score, and the parser and formatter agree for every keyword, not only the three seen. The 21 shrunk counterexamples recorded in tests/r6/mgl/roundtrip/counterexamples/recorded-product.json are removed in the same change. Qt-free core."

**Ledger scope**: Formatter prints an IN-section override `THEME` name that is an MGL keyword so the parser reads it back to the same document; every keyword covered; the 21 recorded keyword-theme counterexamples removed; existing formatter goldens byte-identical. Tests: `core.r6_mgl_roundtrip_properties`, `core.r6_mgl_roundtrip_shrink`, `core.r6_mgl_fmt_keyword_theme`.

## Clarifications

### Session 2026-12-06

- Q: Should keyword theme names be quoted or escaped in the canonical text? → A: No; the grammar already reads a keyword token where a theme name is expected, so the bare keyword is printed and the grammar and MGL version stay unchanged (FR-001, FR-003; lead default, reversible).
- Q: Does the fix also open override ENGINE, PARAM names and FOLLOW HARMONY targets to keywords? → A: No; those positions read only identifiers, so they keep refusing with `mgl.fmt.unrepresentable` and the test checks one of them (FR-006, Edge Cases).
- Q: How is recorded-product.json updated? → A: By the suite's own `--write` mode after the fix, never by hand (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan whose override names a keyword theme formats and round-trips (Priority: P1)

A person or agent writes an MGL plan (as JSON or text) in which a track's section override (`IN <SECTION> { THEME <name> }`) names a theme or phrase whose name is also an MGL keyword, such as `BEAT`, `BPM` or `LENGTH`. Today `midigenesis mgl format` refuses the plan with `mgl.fmt.unrepresentable` although the parser accepts the same text. After the fix the plan formats to canonical text, that text parses back to the same document, and formatting it again gives the same bytes.

**Why this priority**: the refusal breaks the canonical round-trip promise (MG-156) for valid plans and makes the MG-734 suite carry 21 recorded failures.

**Independent Test**: Build a document whose override theme is `LENGTH`; format, re-parse, compare documents, format again and compare bytes.

**Acceptance Scenarios**:

1. **Given** a document whose override theme is `BEAT`, **When** it is formatted, **Then** no diagnostic is raised and the text contains `IN A { THEME BEAT }`.
2. **Given** that formatted text, **When** it is parsed and formatted again, **Then** the parsed document equals the original (P2) and the second text equals the first byte for byte (P1, P4).
3. **Given** every keyword of the MGL keyword list in turn as the override theme name, **When** each is formatted, parsed and formatted again, **Then** all succeed with equal documents and identical bytes.

---

### User Story 2 - The property suite no longer records the keyword-theme failures (Priority: P1)

The MG-734 round-trip suite keeps a file of known product failures and flags a recorded entry that stops failing as stale. After the fix the 21 keyword-theme entries are removed in the same change, the suite passes and reports no stale entry.

**Why this priority**: leaving stale entries makes the suite fail; removing them proves the fix covers every recorded case.

**Independent Test**: Run `core.r6_mgl_roundtrip_properties` and `core.r6_mgl_roundtrip_shrink`; read recorded-product.json.

**Acceptance Scenarios**:

1. **Given** the fixed formatter, **When** the property suite runs, **Then** it passes and reports zero stale entries and zero new failures.
2. **Given** recorded-product.json after the change, **When** it is read, **Then** it holds none of the 21 keyword-theme entries (the counterexample list is empty if no other product failure exists).

### Edge Cases

- Override positions whose grammar accepts only plain identifiers (override `ENGINE`, `PARAM` names, `FOLLOW HARMONY` target) keep refusing keywords with `mgl.fmt.unrepresentable`; this feature changes only theme names.
- A track-level `THEME` naming a keyword already prints the keyword; it stays byte-identical.
- A theme name that is not a valid identifier at all (invalid characters, over 64 characters) is unchanged in behaviour (refused by validation as before).
- A keyword in another case (`beat`) is an ordinary identifier and already round-trips; it stays covered by the test.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The formatter MUST print an IN-section override theme name that is an MGL keyword as the bare keyword (the grammar already accepts a keyword token where a theme or phrase name is expected), with no diagnostic.
- **FR-002**: For every word in the MGL keyword list, a document whose override theme is that word MUST format, re-parse to an equal document (equal means the canonical JSON of both documents is byte-identical) and format again byte-identically; its JSON form MUST format to the same text (P4).
- **FR-003**: The MGL grammar MUST NOT change (no new quoting or escaping form); the MGL version stays 1 and the MGL reference needs no grammar edit.
- **FR-004**: All other formatter output MUST stay byte-identical: the existing formatter goldens and the identifier-only positions keep their current behaviour.
- **FR-005**: The 21 keyword-theme entries MUST be removed from tests/r6/mgl/roundtrip/counterexamples/recorded-product.json in the same change, regenerated by the suite's own `--write` mode.
- **FR-006**: A new test `core.r6_mgl_fmt_keyword_theme` MUST check FR-002 over the full keyword list (read from the lexer's list, not a copy) and also check that override `ENGINE` with a keyword is still refused.
- **FR-007**: The change MUST stay in the Qt-free core and make no network, file or provider access.

### Key Entities

- **Override theme name**: the theme or phrase named inside `IN <SECTION> { THEME <name> }` of a track.
- **Recorded product counterexample**: an entry of recorded-product.json (input hash, property, shrunk text, reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of MGL keywords (the full list, 53 words at this revision) round-trip as override theme names (P1, P2, P4).
- **SC-002**: recorded-product.json holds 0 of the 21 keyword-theme entries; the suite reports 0 stale entries.
- **SC-003**: 100% of existing formatter goldens are byte-identical (evidence: the existing MGL formatter, grammar and CLI suites `mgl.*`, `cli.mgl_*`, `core.r6_mgl_*` pass with no golden edit in the full Release ctest log).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_roundtrip_properties|core\.r6_mgl_roundtrip_shrink|core\.r6_mgl_fmt_keyword_theme)$"` passes.

## Assumptions

- The parser's name rule already accepts a keyword token after `THEME` inside an override block (the refusal is formatter-only); the test proves this for every keyword.
- Whether the named theme exists is a semantic check, independent of formatting; the round-trip covers syntax only.
