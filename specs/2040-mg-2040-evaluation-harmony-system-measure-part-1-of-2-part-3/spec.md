# Feature Specification: Brief key scored against the key heard in the notes (MG-2040)

**Feature Branch**: `feat/g018-evaluation`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-2040 (evaluation: harmony, system: measure, part 3: requested versus estimated key). Acceptance AC-4:
"Brief adherence compares the requested key with the key estimated from the notes, not the declared key. Test
adherence.requested_vs_estimated_key [fail: The declared key is compared with itself and always passes.]"

## Background

Brief adherence (the `evaluate.adherence` tool and `studio adherence`) checks a song against a brief item by item. Its
key item today passes when the requested key equals the key the song *declares* in its metadata. The key heard in the
notes is only printed beside it. A song that declares D minor while its notes are plainly in E major therefore passes a
"D minor" brief: the check compares the song's own label with the request and never looks at the music. The newer
per-field adherence instrument already uses the notes only; the brief items should agree with it.

## Clarifications

### Session 2026-12-19

- Q: Which surfaces show the corrected key item? → A: Every surface that runs the brief items: the `evaluate.adherence`
  MCP tool and `studio adherence` (both go through the same brief adherence routine); no other caller reads the key item.
- Q: Does an ambiguous estimate (tie or third-poor) count as met when the requested key is among the tied keys? → A: No;
  only status "met" passes (FR-005); the text names the tie so the person can see why.
- Q: Should old saved adherence reports be rewritten? → A: No; reports are recomputed on demand and nothing stored is
  migrated. The change is announced in the tool description (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong key fails even when the label says otherwise (Priority: P1)

A person (or an AI role) asks for a song in D minor and checks the result against the brief. The song's metadata says D
minor, but the notes are in E major. The key item must fail and say which key the notes are in.

**Why this priority**: this is the defect named in the acceptance: a check that always passes protects nothing.

**Independent Test**: build a song whose declared key is D minor and whose notes are an E major scale and cadence,
check it against a brief asking for D minor, and read the key item.

**Acceptance Scenarios**:

1. **Given** a song declared D minor whose notes are in E major, **When** it is checked against a brief asking for D
   minor, **Then** the key item is not satisfied, the hard-violation flag is set, and the actual text names E major as
   the key estimated from the notes and D minor as the declared key, shown for reference only.
2. **Given** a song declared C major whose notes are in D minor, **When** it is checked against a brief asking for D
   minor, **Then** the key item is satisfied (the label does not matter, the notes do).
3. **Given** a song declared D minor whose notes are in D minor, **When** it is checked against a D minor brief,
   **Then** the key item is satisfied.

---

### User Story 2 - No estimate, no pass (Priority: P2)

When the key cannot be estimated from the notes (no pitched note, a flat pitch distribution, a tie between candidate
keys, or a scale without a clear third), the key item is not satisfied and says why, whatever the song declares.

**Why this priority**: otherwise the declared label would return as a fallback and the defect would come back for
drum-only or ambiguous songs.

**Independent Test**: check a drum-only song declared D minor against a D minor brief.

**Acceptance Scenarios**:

1. **Given** a drum-only song declared D minor, **When** it is checked against a D minor brief, **Then** the key item is
   not satisfied and its actual text says the key cannot be estimated from the notes and why.
2. **Given** a song whose notes leave two keys tied, **When** it is checked against one of the tied keys, **Then** the
   item is not satisfied and the text names the tie.

### Edge Cases

- A modal request (for example D dorian) is met only when the estimate has the same tonic and the notes use the
  requested mode's pitch-class set (the shared notes-only rule of MG-1054).
- Minor-family requests (minor, aeolian) and major-family requests (major, ionian) are met by an estimate of the same
  family, as before.
- A brief without a key produces no key item, as before.
- Section-level keys inside a structured brief (MG-271 structure items) are out of scope and keep their behaviour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The brief adherence key item MUST decide its verdict from the key estimated from the notes only, using the
  shared notes-only key verdict (MG-1054): satisfied only when that verdict is "met".
- **FR-002**: The song's declared key MUST NOT influence the verdict; it MAY be shown in the actual text, labelled as
  declared and for reference only.
- **FR-003**: The actual text MUST name the estimated key first (for example "E major (estimated from the notes;
  declared D minor, not used)").
- **FR-004**: When the notes give no estimate (no pitched note or a flat distribution), the item MUST be not satisfied
  and its actual text MUST say that the key cannot be estimated from the notes and why, whatever the declared key.
- **FR-005**: When the verdict is ambiguous (a tie or a third-poor estimate), the item MUST be not satisfied and the
  actual text MUST name the reason.
- **FR-006**: The key item stays a hard item with the same name ("key") and the same requested text, so scores and the
  hard-violation flag keep their meaning.
- **FR-009**: The corrected key item MUST appear on every surface that runs the brief items: the `evaluate.adherence`
  MCP tool and `studio adherence`.
- **FR-007**: The `evaluate.adherence` tool description and its `brief.key` field description MUST say the requested key
  is compared with the key estimated from the notes.
- **FR-008**: The change MUST NOT alter the per-field adherence instrument, the key estimator, the CHART, the metric
  registry, frozen experiment records or the section-level structure key check.

### Key Entities

- **Requested key**: the key named in the brief (tonic and mode).
- **Estimated key**: the key the notes-only estimator reads from the pitched notes, with its status (met, violated,
  ambiguous, not estimable).
- **Declared key**: the key the song's metadata states; reference only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted case (declared key equals the request, notes in another key) fails the key item, and the test
  `adherence.requested_vs_estimated_key` checks it.
- **SC-002**: A song whose notes are in the requested key passes the key item whatever key it declares (at least one
  case with a different declared key).
- **SC-003**: A song with no pitched note never passes the key item (one planted case).
- **SC-004**: The existing adherence, instrument and MCP evaluation tests still pass, apart from expectations that
  encoded the declared-key verdict, which are updated and listed in the plan.

## Assumptions

- The shared notes-only verdict of MG-1054 is the agreed reading of "the key estimated from the notes"; no new key rule
  is introduced.
- Callers that only read the score (weights, hard flag) need no change.
- No metric registry id is added or changed, so research's evidence captures are untouched.
