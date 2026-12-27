# Feature Specification: Common patterns are labelled common, apart from near-copies (MG-3383)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3383, full-review group DRAFT-07d (owner decision 297, group R7-G098): "Common idioms labelled
common, apart from near-copies" (four asks: CX012-0047, CX012-0247, CX015-0018, CX016-0214; docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md).

## Clarifications

### Session 2026-12-22

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Which sequences are "the row's shared sequences"? → A: The distinct 6-note sequences found both in the song line
  and in the reference line of that row, as the overlap counts them.
- Q: What label does a hit row with no shared sequence get? → A: `near_copy` with share 0 (the conservative choice: a
  hit is never called common without evidence).
- Q: Does a background piece equal to the reference count? → A: Yes; the background is the person's declared corpus and
  is used as declared. The rule text says so.
- Q: Where does the classification show? → A: In the report JSON of `studio screen`, whose references manifest may
  declare the background (MG-1242); no new command or option. The tool `score.screen` takes no background on main, so
  its report is unchanged; background support there is a proposed later split.

## Background: what exists on main

- `studio screen` compares the song's lines with reference lines by shared 6-note sequences (six pitch
  intervals and duration ratios in a row, so seven notes) and calls a match row a hit when its overlap reaches the threshold or it shares a run of 8 notes over
  8 beats (MG-669, MG-1243).
- With a declared background corpus (MG-1242, at most 64 pieces with provenance) each match row also carries a
  weighted overlap, in which sequences found in many background pieces count less. No row says whether its shared
  material is a common pattern or a near-copy, and none names the background pieces that hold the pattern.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX012-0047 | A genre idiom is labelled common with its source. | US1 |
| AC-2 | CX012-0247 | A real near-copy is not hidden as common. | US2 |
| AC-3 | CX015-0018 | Same text; three-way synthetic check (common, near copy, unrelated). | US1, US2 |
| AC-4 | CX016-0214 | Same text, with the place to look at. | US1; the place is the row's `passage` (MG-1244) |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A common pattern is labelled common with its source (Priority: P1)

**Why this priority**: a blues bass that everybody plays looks like a copy today.

A musician screens a song whose bass walks a twelve-bar blues pattern that the reference also uses. With a background
corpus of other pieces that use the same pattern, the hit row says "common pattern" and names the background pieces
that hold it.

**Independent Test**: synthetic, project-written material. The pattern: a 12-bar walking bass in quarter notes, each
bar walking root, third, fifth, sixth of its chord, chords I I I I IV IV I I V IV I V. The song's bass and the
reference's bass both play it in C (48 notes); three of five background pieces play it in other keys (the sequences
compare intervals, so the key does not matter) and two hold unrelated material. Every other track is unrelated. The
song's bass row against the reference is a hit; its classification is `common_pattern` with share 1 and sources the
three pieces, each holding all the row's shared sequences.

**Acceptance Scenarios**:

1. **Given** a hit row whose shared 6-note sequences are, at a share of at least 0.8, each found in at least 2
   background pieces, **When** the song is screened with that background, **Then** the row's classification label is
   `common_pattern`, with its common share and the background pieces holding its shared sequences (label and count).
2. **Given** the same hit, **When** it is screened, **Then** the row's `hit`, `run_hit` and the report's outcome are
   the same as without the classification.

---

### User Story 2 - A near-copy is never hidden as common (Priority: P1)

A musician whose song repeats a distinctive motif is told so, even when one bar of it is common.

**Why this priority**: a copy called common would be worse than no label.

**Independent Test**: a distinctive 16-note motif copied from the reference; only its first 6-note sequence is held by
two background pieces, and none of its other sequences by any piece, so the share is far under 0.8. The row is labelled
`near_copy` and lists those two pieces as sources. Planted fault "common when any shared sequence is common": that rule
labels this row common, and the test rejects it.

**Acceptance Scenarios**:

1. **Given** a hit row whose common share is under 0.8, **When** it is screened, **Then** its label is `near_copy`
   with its common share.
2. **Given** a row that is not a hit, **When** it is screened with a background, **Then** its label is `no_hit` and its
   sources list is empty.
3. **Given** a hit row with exactly 5 distinct shared sequences, 4 of them common, **When** it is screened, **Then** its
   share is 0.8 and its label is `common_pattern` (the boundary is inclusive).

### Edge Cases

- No background corpus: no row gains a classification and the report bytes are unchanged (the weighting block already
  says "no background corpus declared").
- A hit row with no shared 6-note sequence: `near_copy` with share 0 (Clarifications).
- A background piece equal to the reference: counted like any other piece.
- Combined mode: the classification uses the row's final hit flags (after the minimum-span rule of MG-3806).
- Many background pieces hold the pattern: at most 8 are listed, by count of shared sequences held, then label order;
  `sources_dropped` counts the rest.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a declared background corpus, every match row MUST carry a classification: `label`
  (`common_pattern`, `near_copy` or `no_hit`), `common_share`, `sources` and `rule`.
- **FR-002**: `common_share` MUST be the share of the row's distinct shared 6-note sequences (found both in the song
  line and the reference line of the row) that are found in at least 2 background pieces, 0 when there are none. A piece holds a sequence when any of its
  screened lines contains it (each piece counted once, as in MG-1242's document frequency); a hit row is `common_pattern` when the share is at least 0.8 and `near_copy` otherwise; a row
  that is not a hit (neither `hit` nor `run_hit`) is `no_hit`.
- **FR-003**: For a hit row, `sources` MUST list the background pieces holding at least one of the row's shared sequences, each with
  its label and the number of shared sequences it holds, at most 8, by that number and then label order, with
  `sources_dropped`; for a `no_hit` row `sources` is empty and `sources_dropped` 0.
- **FR-004**: The classification MUST NOT change `hit`, `run_hit`, `max_overlap`, the outcome or the order of the rows. A row labelled
  `common_pattern` stays a hit.
- **FR-005**: Without a background corpus, the report MUST be byte-identical to today's (the golden
  tests/fixtures/r6_screen/golden_screen.json unchanged), and the report of the tool `score.screen` stays unchanged.
- **FR-006**: Every classification MUST carry this rule text: "common = held by at least 2 background pieces;
  common_pattern when at least 0.8 of the shared sequences are common; describes the declared background only, never a
  legal or merit judgement; hits are unchanged; the numbers 2 and 0.8 are not calibrated".
- **FR-008**: The description of the command's output and its public page (docs/cli/README.md, `studio screen`) MUST name
  the background list, the three labels and that the numbers 2 and 0.8 are not calibrated.
- **FR-007**: The screen stays read-only, offline and deterministic. Tests use synthetic, project-written material only.

### Key Entities

- **Classification**: label, common share, sources (label, sequences held), sources dropped, rule.

## Success Criteria *(mandatory)*

- **SC-001**: The blues fixture: `common_pattern`, sources the three background pieces.
- **SC-002**: The distinctive motif: `near_copy`; the planted fault "any common sequence" fails the test.
- **SC-003**: Hit flags and outcome are equal with and without the background for every fixture row.
- **SC-005**: `studio screen` with a manifest that declares a background gives the labels on the person's way.
- **SC-004**: The golden_screen.json run is byte-identical.
- **SC-006**: The description of the command's output and docs/cli/README.md (studio screen) name the background list, the three labels
  and that 2 and 0.8 are not calibrated (FR-008).

## Assumptions

- The background corpus is the one of MG-1242 (labels, provenance, at most 64 pieces); its document frequencies are
  reused.
- Combined-mode spans (`spans.entries`) are not classified here: a proposed later split. This label is a property of
  a match row; the per-reference local summary of MG-3382 is a separate observable.
- The numbers 2 and 0.8 are recorded defaults (research.md R1), not calibrated.
- Out of scope: legal claims.
