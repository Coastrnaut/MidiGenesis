# Feature Specification: Song factory per-song listening notes (notes.txt parity) (MG-3663)

**Feature Branch**: `feat/mg-3673-factory-next`

**Created**: 2026-12-17

**Status**: Draft

**Input**: Owner decision 200 (feature parity with the funk and industrial factory; parity checklist gap G-1). Each delivered song of the old factory had a notes.txt, written by its scripts, that told a person what the song is and where to listen, and that nobody had listened to it yet. The in-app factory needs the same, built from the MG-3659 per-song record. Predecessors: MG-3657, MG-3658 (ledger); this feature reads only the MG-3659 record, so it does not wait on them.

## Clarifications

### Session 2026-12-17

- Q: Is writing notes.txt itself recorded as an event in the song's log? → A: No. notes.txt is a derived file; the notes check (FR-007) proves it matches the record. Only the person's listening is an event. The record check therefore treats notes.txt like record.json and events.jsonl: never an unrecorded file. (Lead decision, reversible.)
- Q: Which facts are shown, and in what form? → A: From `data.facts`: `bars` (whole number), `seconds` (shown as M:SS), `bpm`, `metre` (text), `feel` (text), `lanes_used` and `lanes_total` (whole numbers). Missing keys are left out of the line; other keys are ignored. (Lead decision, reversible.)
- Q: Which phrases count as quality words? → A: A fixed list, matched case-insensitively as whole words or phrases: "sounds good", "sounds great", "great", "excellent", "amazing", "beautiful", "catchy", "masterpiece", "perfect", "best", "brilliant", "stunning", "awesome", "fantastic". Version `mg.factory.notes/1`. (Lead decision, reversible.)
- Q: How is the twist shown? → A: `Twist: <variant id> (rule <rule>)`, or `Twist: none` when the manifest has no variant or the id is "none". (Lead decision, reversible.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Notes for a delivered song (Priority: P1)

A person opens a delivered song's folder and reads notes.txt. It says which run and cell the song is, how it was made (arm, route, model, effort, date), that nobody has listened to it yet, the measured facts recorded for it, where to listen, its twist, the remarks of the checks, likeness remarks, the read-back of the brief and any overrides.

**Why this priority**: This is what a person used to choose what to listen to and how.

**Independent Test**: Build a dev record with a header, a send, a result, a scores step with facts and a delivered state; write the notes; compare with a pinned expected text.

**Acceptance Scenarios**:

1. **Given** a delivered dev record with no listen event, **When** notes are written, **Then** notes.txt contains the line `Listening: not listened to yet.` and every recorded section, in a fixed order.
2. **Given** the same record, **When** notes are written twice, **Then** the two files are byte-identical.
3. **Given** a record without a scores step, **When** notes are written, **Then** the facts line reads `Facts: none recorded yet.` and the empty lists are left out.

---

### User Story 2 - A person's listening is a recorded event (Priority: P1)

A person who listened records it as a `listen` event in the song's record (their name, the text, and optionally where in the song). The notes then quote every listening note with its author and time, and no longer say "not listened to yet".

**Why this priority**: The notes must never claim listening that did not happen, and must show the listening that did.

**Independent Test**: Append a listen event and rewrite the notes.

**Acceptance Scenarios**:

1. **Given** a record with one listen event by a person, **When** notes are written, **Then** the listening section lists it with author, EST time, text and place, and the "not listened to" line is gone.
2. **Given** a listen event whose author is a tool or an agent, **When** it is appended, **Then** it is refused with `factory.record_schema` (only a person listens).
3. **Given** a listen event with empty text or text over 2000 characters, **When** it is appended, **Then** it is refused with `factory.record_schema`.

---

### User Story 3 - Held songs and staleness (Priority: P1)

A held song's notes start with `HELD BACK:` and its recorded reasons. Notes are never hand-edited: a check regenerates them from the record and reports any difference.

**Why this priority**: Held songs must be obvious, and notes must stay true to the record.

**Independent Test**: Write notes for a held record; then edit notes.txt by hand and run the check.

**Acceptance Scenarios**:

1. **Given** a record whose state is held with reasons R1 and R2, **When** notes are written, **Then** the first line is `HELD BACK: R1; R2`.
2. **Given** notes.txt edited by hand, **When** the notes are checked, **Then** the check fails with `factory.notes_stale`; when notes.txt is missing, it fails with `factory.notes_missing`.
3. **Given** a record whose log is broken or a file differs from the log, **When** notes are written, **Then** they are refused with `factory.notes_record` and no notes.txt is written.

---

### User Story 4 - No quality claims (Priority: P2)

**Why this priority**: The factory must never claim a song sounds good (owner rule: metrics are guards; no fabricated listening).

**Independent Test**: Plant a tool-written remark with a quality word.

**Acceptance Scenarios**:

1. **Given** a scores step whose remarks, listen-for, likeness or read-back text contains a phrase from the fixed quality-word list (for example "sounds good", "great", "catchy"), **When** notes are written, **Then** they are refused with `factory.notes_quality`, naming the phrase and the field.
2. **Given** a person's listen text containing such a word, **When** notes are written, **Then** it is quoted as written (a person may judge; a tool may not).

### Edge Cases

- A song that is neither delivered nor held (planned, uncertain, replied, failed): notes are refused with `factory.notes_state`, because only finished songs get notes.
- Missing optional header fields (title, profile, family): the title line reads `(untitled)`; other fields are left out.
- Overrides are listed with rule, reason, author and EST time, in log order.
- All times are shown in EST (UTC-5), from the recorded UTC times; the notes never read the clock.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST render a song's notes only from its record (record.json and events.jsonl) and write them as notes.txt in the song folder, with LF line ends and a fixed section order: HELD BACK line (held only), title line, made-by line, purpose line, listening, facts, listen for, twist, check remarks, likeness remarks, read-back, overrides, record head.
- **FR-002**: Until the record holds a `listen` event, the listening section MUST read `Listening: not listened to yet.`; afterwards it MUST list every listen event (author, EST time, text, optional place) in log order.
- **FR-003**: The record MUST accept a new event kind `listen`: author kind person only, `data.text` 1-2000 characters, optional `data.where` up to 200 characters, no files. Any other shape is refused with `factory.record_schema`. A listen event holding a secret-looking value is refused with `factory.record_secret`, as for every event (MG-3659); the notes quote only recorded text.
- **FR-004**: Facts, listen-for places, check remarks, likeness remarks and read-back lines MUST come from the latest `step` event named `scores` (`data.facts`, `data.listen_for`, `data.remarks`, `data.likeness`, `data.readback`); the twist from the header's prompt manifest `variant`.
- **FR-005**: A held record's notes MUST begin with `HELD BACK: ` followed by the latest state event's reasons joined with "; ".
- **FR-006**: Notes MUST be refused with `factory.notes_record` when the record check reports a problem, with `factory.notes_state` when the state is not delivered or held, and with `factory.notes_quality` when tool-written text contains a phrase from the fixed quality-word list.
- **FR-007**: A notes check MUST regenerate the notes and compare them with notes.txt byte for byte: `factory.notes_missing` or `factory.notes_stale` on failure.
- **FR-008**: Rendering MUST be deterministic: the same record gives the same bytes.
- **FR-009**: CLI: `midigenesis factory notes write DIR`, `factory notes check DIR` and `factory notes show DIR` (prints without writing); listening is recorded with the existing `factory record event DIR --kind listen ...`.

### Key Entities

- **Listen event**: a person's recorded listening note (`kind: listen`, `data.text`, optional `data.where`).
- **Scores step data**: the measured facts and the text lists that the notes quote.
- **Notes**: the generated notes.txt; never a source of truth.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A planted delivered record gives notes equal to a pinned expected text, twice in a row.
- **SC-002**: A planted held record's notes begin with `HELD BACK:` and its reasons.
- **SC-003**: Every planted quality phrase in tool-written text is refused; a person's listen text with the same words is kept.
- **SC-004**: A hand edit of notes.txt is reported as stale in every case tested.

## Assumptions

- The scores step data is written by the post-step (MG-3657) or by hand for dev fixtures; this feature only reads it.
- Tests use synthetic dev records only; no private factory data.
- The quality-word list is a fixed list in the product; changing it is a new version of the notes.
