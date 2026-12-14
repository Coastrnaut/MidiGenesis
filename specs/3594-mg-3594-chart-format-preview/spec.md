# Feature Specification: MG Chart format preview (diff only)

**Feature Branch**: `feat/mg-3594-chart-format-spec`

**Created**: 2026-12-14

**Status**: Draft

**Ledger**: MG-3594 is reserved for design v2 F5 (owner decision 99, via the PM) but is not yet in
`.autonomy/ledger.json`; the lead binds it before implementation.

**Input**: User description: "MG-3594 = design v2 F5 chart_format_preview: a read-only, diff-only formatter for MG
Chart. On request only, it reads chart text in either dialect (industrial, funk), names each non-canonical reading as
a named, versioned variant (the funk builder's three lenient readings) plus purely textual normalisations, and returns
a per-change diff over the existing source spans. It never rewrites the user's text: original bytes are kept; the
preview's canonical text must expand to an identical score (v2 equality); any change that would alter a bend or a note
length is reported as a proposal, never applied. Both legacy dialects stay readable unchanged. Reuses F1 chart_check's
(MG-3593) diagnostic code, severity and phase. Surfaces: core, `studio chart format`, MCP chart.format_preview."

## Context

Sources: the PM's design v2 entry and the owner's decisions on it (STEER.md on `steer/codex`, 2026-12-14 16:50-17:21
EST), Codex's review 2e904db23 (row F1/F5: "Format only on request with a per-change diff and identical expansion. A
changed bend or length is a proposal. Keep both legacy dialects intact") and the folded input dc0ae19ad. The funk
builder accepts three lenient readings (MG-3570 FR-003): bracketed chords in `N` lines, a mark written after an `M`
length, and `O` in drum rows. Today those are read silently. F5 names them and shows, on request, what a canonical
form of the same song would look like, change by change, without ever touching the person's or the AI's text.

## Clarifications

### Session 2026-12-14

- Q: Does the preview ever write the formatted text anywhere (file, workspace version)? → A: No. It returns the change
  list and a diff; applying it is out of scope (a later feature, through the staged-proposal path of F3). Reversible
  default: the smallest safe surface.
- Q: What happens when F1 chart_check reports a blocking problem? → A: The preview returns F1's diagnostics unchanged
  and no changes, because identical expansion cannot be proven on a chart that does not build.
- Q: Which textual normalisations are in version 1? → A: Only two, both outside comment lines and fences: trailing
  spaces and tabs at the end of a statement line are removed, and runs of spaces or tabs between words of a statement
  become one space. Line endings, blank lines, comments, case, number spelling and the text of a header title are
  left alone. Reversible: more rules arrive as a new rules version.
- Q: Is `O` in a funk drum row rewritten? → A: No. No other letter gives loudness 106, so it is reported as a named
  variant with no rewrite ("kept"), never as an error.
- Q: How does an MCP caller give the chart? → A: As inline text plus dialect, or as an opaque project id whose head
  version keeps a chart source (MG-3573); never as a path.
- Q: What does `studio chart format` print and return? → A: One JSON object on standard output (schema
  `mg.chart.format/1`, the same object the core and MCP give), with the unified diff as a field; exit 0 for both
  `identical` and `refused` verdicts, the usual studio usage and input codes otherwise; it has no option to write.
- Q: Is there a size limit for the input? → A: No new limit: the CLI reads any file the MG-3570 reader reads, and MCP
  inline text stays under MCP's existing request-size quota (refused there, as today).
- Q: Are F1's non-blocking diagnostics part of the identical-expansion check? → A: No. Equality is the score only
  (FR-005); the preview reports the source's F1 diagnostics as they are and does not compare excerpts or wording.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the canonical form as a diff (Priority: P1)

The person (or an AI through MCP) asks for a format preview of a funk chart that uses bracketed chords and a mark
after a melody length. The preview lists each change (line, byte span, variant name and version, old text, new text)
and a unified diff, and says the formatted text expands to the same score. The source text is unchanged.

**Why this priority**: it is the feature: lenient readings become visible and named, nothing is fixed silently.

**Independent Test**: preview a small funk chart holding `N 11:0.4:[E3 A3 C#4]:56` and `M A4 4\`; check the two
changes, the diff, the identical-expansion verdict, and that the input bytes and their SHA-256 are unchanged.

**Acceptance Scenarios**:

1. **Given** a funk chart with a bracketed `N` chord, **When** previewed, **Then** one change of variant
   `funk.n_bracket_chord/1` rewrites `[E3 A3 C#4]` to `E3,A3,C#4` on that line and span.
2. **Given** a funk chart with `A4 4\`, **When** previewed, **Then** one change of variant
   `funk.m_mark_after_length/1` rewrites it to `A4\ 4`.
3. **Given** any previewed chart, **When** the formatted text is expanded, **Then** its score equals the source's
   score under v2 equality, and the preview reports `expansion: identical`.
4. **Given** a canonical chart, **When** previewed twice (and the formatted text previewed again), **Then** the change
   list is empty and the formatted text equals the source byte for byte.

---

### User Story 2 - A change that would alter the music is a proposal (Priority: P1)

Some readings cannot be made canonical without changing what sounds. Example: a mark after a length on a bracketed
chord (`[A4 C5] 4\`) is dropped by the funk builder; writing it where it would count adds a bend. The preview lists
such a case as a proposal with its reason and leaves it out of the formatted text.

**Why this priority**: the owner's rule: a changed bend or length is a proposal, not a silent fix.

**Independent Test**: preview a chart holding `[A4 C5] 4\`; the change is kind `proposal`, the formatted text keeps
the line as it was, and expansion is still identical.

**Acceptance Scenarios**:

1. **Given** a reading whose canonical form would change a bend, a note length or any other expanded event, **When**
   previewed, **Then** it is listed as kind `proposal` with the expected effect, and the formatted text does not
   contain it.
2. **Given** a candidate rewrite that fails the identical-expansion self-check, **When** previewed, **Then** that
   change is demoted to a proposal with reason `expansion_changed`, and the remaining changes still expand
   identically.

---

### User Story 3 - Both dialects and every surface agree (Priority: P2)

The industrial dialect (with its older `PART` form) and the funk dialect are both previewed; `O` in a funk drum row is
reported as a kept variant; the core call, `studio chart format` and MCP `chart.format_preview` give the same result.

**Why this priority**: both legacy dialects must stay readable unchanged, and the studio and outside agents must see
one answer.

**Independent Test**: preview one industrial and one funk fixture through all three surfaces and compare the JSON.

**Acceptance Scenarios**:

1. **Given** a funk drum row using `O`, **When** previewed, **Then** a `kept` change of variant `funk.drum_o/1` is
   listed with no new text.
2. **Given** the same chart, **When** previewed through the core, the CLI and MCP, **Then** the change lists, diff and
   verdict are identical.
3. **Given** an industrial chart, **When** previewed in the funk dialect, **Then** the preview reports what the funk
   reading reports (it never guesses or switches dialect, as MG-3570).

### Edge Cases

- Chart with F1 blocking problems: no changes, F1's diagnostics returned (code, severity, phase as F1 defines them).
- Empty text or a chart that writes no notes: refused with `chart.format.nothing`, no diff.
- Mixed or CRLF line endings: every line keeps its own ending; only the changed bytes inside a line differ.
- Invalid UTF-8: preview refused with `chart.format.encoding` (the formatter cannot promise untouched bytes after the
  reader's replacement characters).
- Comment lines and code fences: never changed.
- Two changes on one line: both listed with disjoint spans, in column order.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The preview MUST run only when asked (a core call, `studio chart format`, or MCP `chart.format_preview`);
  no other path (import, save, check, send) formats text.
- **FR-002**: The preview MUST never modify, store or write the input text, a file or a workspace version; its output
  is a change list, a unified diff, the input SHA-256, the formatted text's SHA-256 and a verdict.
- **FR-003**: Each change MUST carry: line (from 1), byte span (MG-3570 columns), kind (`normalisation`, `variant`,
  `kept`, `proposal`), rule or variant name with version, old bytes, new bytes (empty for `kept`), and for a proposal
  its reason and expected effect.
- **FR-004**: Version 1 MUST name exactly these variants: `funk.n_bracket_chord/1`, `funk.m_mark_after_length/1`,
  `funk.drum_o/1`; and these normalisations: `text.trailing_space/1`, `text.inner_space/1`. Rules version string:
  `mgchart-format/1`. Canonical forms:

  | Rule | Old | New | Kind |
  |---|---|---|---|
  | `funk.n_bracket_chord/1` | `[E3 A3 C#4]` inside an `N` line | `E3,A3,C#4` | variant |
  | `funk.m_mark_after_length/1` | `A4 4\` in an `M` line (marks after the length) | `A4\ 4` (marks on the note) | variant; on a bracketed chord token (`[A4 C5] 4\`) a proposal, because the builder drops that mark |
  | `funk.drum_o/1` | `O` in a funk drum row | unchanged | kept |
  | `text.trailing_space/1` | spaces or tabs at the end of a statement line | removed | normalisation |
  | `text.inner_space/1` | a run of spaces or tabs between words of a statement | one space | normalisation |

  The three `funk.*` rules apply only when the dialect is `funk`; in the industrial dialect only the two `text.*`
  rules apply, and the older industrial `PART` form is left as written.
- **FR-005**: The formatted text MUST expand to a score equal to the source's under design v2 equality (lanes in
  order including empty lanes, every note's ticks, pitch and velocity after swing and seeded timing, controller and
  bend order, tempo in microseconds, metre and section boundaries) and with the same event IDs; a change that breaks
  this MUST be demoted to a proposal (`expansion_changed`) and left out.
- **FR-006**: A reading whose canonical form would change a bend, a note length or any other expanded event MUST be
  reported as a proposal and never applied.
- **FR-007**: Only bytes inside a statement's span (MG-3570 `statementSpan`) may change; comment lines, code fences,
  blank lines, each line's ending and the header title text MUST stay identical; formatting
  the formatted text again MUST give no changes (idempotent).
- **FR-008**: Both dialects MUST keep being read exactly as today (MG-3570..3572 unchanged); the preview adds no new
  grammar and refuses nothing the reader accepts.
- **FR-009**: When F1 chart_check (MG-3593) reports a blocking problem, the preview MUST return F1's diagnostics
  (its code, severity and phase, not redefined here) and no changes. F5's own refusals use the `chart.format.*` codes
  listed in Edge Cases.
- **FR-010**: The core function, the CLI command and the MCP read tool MUST give identical results for the same input
  and dialect; the MCP tool takes inline text or an opaque project id, never a path, and has no write effect.
- **FR-011**: The feature MUST stay offline and Qt-free in the core: no provider, no network, no file access in the
  core.
- **FR-012**: All three surfaces MUST return the one `mg.chart.format/1` object; the CLI prints it on standard
  output and exits 0 for `identical` and `refused` verdicts.

### Key Entities

- **Format change**: one listed difference (FR-003).
- **Format preview**: the change list, diff, two hashes, the rules version and the verdict (`identical`, or
  `refused` with codes).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every chart of the MG-3574 corpus that builds (both dialects), the preview's formatted text expands
  identically to the source (0 mismatches) and leaves the source bytes unchanged (input hash equal before and after).
  Charts that are refused are counted and reported per dialect beside the total, never dropped from the denominator.
- **SC-002**: Formatting the formatted text gives 0 changes on every corpus chart.
- **SC-003**: Each of the three funk variants and the two normalisations is found at its known line and span in its
  fixture, with 0 extra changes on a canonical control chart.
- **SC-004**: The proposal fixture (`[A4 C5] 4\`) yields exactly one proposal and 0 applied changes on that line.
- **SC-005**: Core, CLI and MCP outputs are byte-identical JSON for the five fixtures.
- **SC-006**: One preview of any corpus chart finishes in under 1 second on the record machine, measured in the corpus
  run (the slowest chart and its time are reported).

## Assumptions

- F1 chart_check (MG-3593, built in parallel in slot-4) provides the diagnostic code, severity and phase model and a
  "has blocking problem" answer; until it merges, implementation waits on it (spec work does not).
- Registering `chart.format_preview` in the composer role table follows the owner's role-swap decision (design v2
  decision 3) and the 16-tool role cap; this feature adds the MCP registry entry and the role entry only if the F1
  chart binding leaves room, otherwise the role entry moves to the role-swap change.
- The lenient-builder changes of 2026-12-13 20:36 and 21:07 are already covered by the three funk variants; any other
  lenient reading found later becomes a new variant version, not a silent rule.
- Applying a preview (writing the formatted text as a new version) is out of scope and would go through F3's staged
  proposals.
