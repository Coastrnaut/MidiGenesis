# Feature Specification: Prompt word scope, weight profiles shown, generated alias page and calibration examples (MG-3841)

**Feature Branch**: `feat/g-splits-2` (spec directory `3841-mg-3841-mg-2603-prompt-scope-calibration`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-3841, MG-2603 part 2 (split by the lead under owner decision 322). Scope: "a cultural-scope
statement for prompt words, the weight profiles shown to the person, the alias page generated with a stale check, and
calibration examples for derived and neutral profiles". Acceptance AC-1: "the scope statement and the weight profiles
are shown; the alias page is generated and a stale page fails its check; calibration examples for derived and neutral
profiles are tested". Part 1 is `specs/2603-mg-2603-extends-mg-634-prompt-aliases-and-analysis-profiles`.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default.

- Q: Which part of the guide becomes generated? → A: Only the "Alias table" subsection: it is replaced by the generated block (scope statement, alias table with its total line, profile table with the basis counts). The hand-written explanation around it (how a prompt, key and tempo are read, why these aliases) stays hand-written and is not checked.
- Q: Is the scope statement added to `aliases --resolve` or to the fallback notice? → A: No. Both outputs stay byte-identical (FR-007); the statement is shown by `aliases --scope` and on the page.
- Q: How are weights printed and checked? → A: Three decimals, rounded to nearest; the sum check (SC-002) uses the unrounded values.
- Q: Does the page check look outside the markers? → A: No. Only the lines between the begin and end markers are compared; the rest of the guide may change freely.
- Q: What does the profile table on the page show? → A: One row per catalogued preset (preset, basis, with `derived:<profile>` naming the base), then one line `Profiles: <a> authored, <d> derived, <n> neutral.`; the per-metric weights are shown by `aliases --profiles`, not on the page.

## What already exists (MG-634, MG-3743, MG-2603 part 1)

- `midigenesis aliases` lists `phrase<TAB>preset<TAB>origin` rows and a last line `<n> aliases`;
  `midigenesis aliases --resolve TEXT` prints one prompt's resolution as JSON.
- Every catalogued preset has an analysis weight profile whose basis is `authored`, `derived:<authored profile>` or
  `neutral`; `analyze` prints the basis of the profile it used. The weights themselves are not shown anywhere.
- The reference section "Prompt aliases: which words choose a preset" in the engines guide holds an alias table copied
  by hand from the command output. Nothing checks that it is current: after a preset or synonym change it goes stale
  silently (MG-2603 AC-2).
- Nothing says which musical cultures the prompt words cover. The table holds English genre names, mostly of
  Western popular, dance and art music; a word from another tradition falls back (announced) like any unknown word.
- No test computes a derived or neutral profile's composite independently of the code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person reads what the prompt words cover (Priority: P1)

A person who writes a prompt in their own musical vocabulary wants to know, before generating, which kinds of genre
words the offline reader knows and what happens to the others.

**Independent Test**: run the scope command and read the statement; read the same statement on the reference page.

**Acceptance Scenarios**:

1. **Given** the alias command with the scope option, **When** it runs, **Then** it prints the cultural-scope statement:
   the words are English genre, style and form names; they come mostly from Western popular, dance, jazz and art-music
   traditions as covered by the preset catalogue; a word from any other tradition, language or spelling selects no
   preset and the fallback is announced; a word is never translated or guessed; the table records the catalogue's
   coverage, not a judgement of any music.
2. **Given** the generated reference page, **Then** the same statement appears there, word for word.
3. **Given** a fallback notice, **Then** it is unchanged (the statement is not added to every generation).

### User Story 2 - The person sees each preset's weight profile (Priority: P1)

A person who wants to know what the composite score rewards for their preset reads the profile: its basis and each
metric's weight.

**Independent Test**: list the profiles; every catalogued preset appears once with its basis and weights summing to 1.

**Acceptance Scenarios**:

1. **Given** the alias command with the profiles option, **When** it runs, **Then** it prints one line per catalogued
   preset in catalogue order: preset id, basis (`authored`, `derived:<profile>` or `neutral`) and the weights as
   `metric=weight` pairs (largest weight first, ties by metric id, three decimals), and a last line `<n> profiles`.
2. **Given** a derived preset (for example `boom_bap`), **Then** its weights are the weights of the profile it is
   derived from (`lofi_hiphop`), shown with basis `derived:lofi_hiphop`.
3. **Given** a neutral preset (for example `folk_waltz`), **Then** its weights are the common weights and its basis is
   `neutral`.
4. **Given** the generated reference page, **Then** it holds a table of every preset with its basis and the counts of
   authored, derived and neutral profiles.

### User Story 3 - The alias page is generated and a stale page is caught (Priority: P1)

A maintainer changes a preset or a synonym. The reference page's generated block (scope statement, alias table and
profile table) is regenerated from the program, and a check fails while the page is stale.

**Independent Test**: generate the block, compare with the page; plant a stale page and see the check fail with the
first differing line.

**Acceptance Scenarios**:

1. **Given** the alias command with the page option, **When** it runs, **Then** it prints the generated Markdown block
   between a begin and an end marker line.
2. **Given** the engines guide in the repository, **When** the page check runs, **Then** it reports the page current and
   exits 0.
3. **Given** a planted copy of the page with one alias row removed (or one profile basis changed), **When** the page
   check runs, **Then** it exits with a non-zero status and the code `aliases.page_stale`, naming the first differing
   line number and both texts.
4. **Given** a page with no begin or end marker, **Then** the check exits non-zero with `aliases.page_markers`.

### User Story 4 - Derived and neutral profiles have independent calibration examples (Priority: P2)

Reviewers want each non-authored profile kind to be pinned by an example whose expected composite is worked out by
hand, not computed by the code under test.

**Independent Test**: a test feeds fixed metric values to the composite score with a derived and a neutral profile and
compares with hand-computed values.

**Acceptance Scenarios**:

1. **Given** fixed metric values and the neutral profile of `folk_waltz`, **Then** the composite equals the value worked
   out by hand from the common weights (written in the test with its arithmetic) within 1e-9.
2. **Given** the same values and the derived profile of `boom_bap`, **Then** the composite equals the hand-worked value
   from the `lofi_hiphop` emphases and equals the `lofi_hiphop` composite exactly.
3. **Given** a planted profile with one weight changed, **Then** the example's comparison fails (the test proves it
   would catch the change).

### Edge Cases

- A preset whose derived base is missing from the authored set falls back to neutral as today; the profile list shows
  `neutral` for it.
- The page check reads the file as bytes and treats CRLF and LF line ends the same, so a Windows checkout is not stale.
- An unknown option or a positional argument still prints usage and exits 2 (as `aliases extra` does today).
- Options are exclusive: two of `--resolve`, `--scope`, `--profiles`, `--page`, `--check-page` together print usage and exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis aliases --scope` prints the cultural-scope statement of US1-AS1 and exits 0; the statement is
  one fixed text held once in the program.
- **FR-002**: `midigenesis aliases --profiles` prints every catalogued preset's weight profile as in US2-AS1 and a last
  line `<n> profiles`; it changes no score.
- **FR-003**: `midigenesis aliases --page` prints the generated block: a begin marker, the scope statement, the alias
  table (phrase, preset, origin) with its total line, the profile table (preset, basis) with the basis counts, and an
  end marker.
- **FR-004**: `midigenesis aliases --check-page FILE` compares the block between the markers in FILE with the generated
  block (line ends normalised) and exits 0 when equal, else exits 6 with `[aliases.page_stale]` and the first differing
  line, or with `[aliases.page_markers]` when a marker is missing; a missing file exits 3.
- **FR-005**: The engines guide's alias reference holds the generated block, and a CTest checks it is current; a second
  CTest checks a planted stale page fails.
- **FR-006**: A core test holds the hand-worked calibration examples of US4 for one derived and one neutral profile and a
  planted-change control.
- **FR-007**: `aliases`, `aliases --resolve`, `generate`, `analyze` and every existing output, golden and hash are
  unchanged.
- **FR-008**: The guide's sentence that tempo words are not read (out of date since MG-2603 part 1) is corrected.

### Key Entities

- **Scope statement**: one fixed text about the cultural coverage of the prompt words.
- **Weight profile view**: preset id, basis, ordered metric weights.
- **Generated alias block**: the Markdown text between the begin and end markers.

## Success Criteria *(mandatory)*

- **SC-001**: The scope statement is shown by one command and on the reference page, identical in both.
- **SC-002**: 100% of catalogued presets are listed with their basis and weights; each listed weight set sums to 1
  within 0.001.
- **SC-003**: The repository page passes its check, and 2 of 2 planted stale pages (removed row, missing marker) fail it.
- **SC-004**: 2 calibration examples (derived, neutral) match their hand-worked values, and 1 planted change is caught.
- **SC-005**: No existing test output, golden or evidence changes.

## Assumptions

- "Shown to the person" means printed by the command line and on the reference page; a studio view is not part of this
  id.
- The statement describes coverage only; it does not add words or presets (no new aliases in this id).
- The check reads the guide directly; documentation stays outside the build (the check is an ordinary CTest of the
  program, like the existing command-output tests).
