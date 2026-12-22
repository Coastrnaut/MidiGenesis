# Feature Specification: MG-3329 Brief read-back with field sources before generation (DRAFT-02a)

**Feature Branch**: `feat/r7-g004-studio-cli`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Full-review group DRAFT-02a, 16 ledger asks with one text: "AC-1 only for digit tempos and key on generate --prompt; AC-2 for metre/length/sections, AC-3 edit, AC-4 word tempo, AC-5 zero sends, and song create read-back all missing" (pg RR12-0010, RR13-0001, CX002-0035, CX007-0014, CX007-0139, CX007-0229, CX007-0237, CX011-0001, CX012-0014, CX012-0230, CX014-0241, CX015-0158, CX016-0030, CX016-0230, CX016-0262, codex-wave-019:44). Source draft DRAFT-02a (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b).

## Clarifications

### Session 2026-12-21

- Q: Are short spoken forms such as "one-twenty bpm" read as a tempo? → A: No. Only the English number words the MG-886 brief reader already reads are read ("ninety", "ninety-two", "one hundred twenty", "two hundred and ten"); "one-twenty" stays unread and the tempo stays the preset default (recommended default, avoids guessing).
- Q: Where do the edits come from, and what does a length edit change? → A: The existing `generate` flags `--tempo`, `--key`, `--meter` and `--bars` are the edits; `--bars` is the length edit and also sets the sections (they are counted from the length). Other flags (`--form`, `--instruments`) are not edits of this read-back (recommended default).
- Q: How is "no provider contact" shown? → A: The CLI route never builds a provider (documented in requestFrom); the core check runs the read-back with no provider object at all and counts sends on a counting mock that is never handed to it; 0 sends (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how the brief was read before any notes exist (Priority: P1)

A musician types a brief and asks for a read-back. For tempo, key, metre, length, sections and instruments they see the value that will be used and where it came from: the words of the brief that stated it, a word that implied it, the preset's default (with the preset named), or their own edit. No file is written and nothing is sent.

**Why this priority**: the core ask (draft AC-1, AC-2, AC-5).

**Independent Test**: run the read-back on fixture briefs and compare the fields, values, sources and spans; confirm no file appears and the offline route made no send.

**Acceptance Scenarios**:

1. **Given** "a lazy ninety beats a minute groove in D minor", **When** read back, **Then** tempo is 90, source stated, span "ninety beats a minute"; key D minor, stated, span "in D minor".
2. **Given** "calm piano piece in D minor", **When** read back, **Then** metre, length and sections are source default with the preset id named, never stated.
3. **Given** "slow lofi hip hop", **When** read back, **Then** tempo source is inferred from the word "slow" with the preset whose band it read.
4. **Given** any brief, **When** read back, **Then** no song file is written and no provider is contacted (the command never builds a provider).

---

### User Story 2 - Correct one field and keep the rest (Priority: P1)

The musician corrects the key (D minor to E minor) and reads back again. Only the key changes, to source edited; every other value and source is unchanged, and the song made with the same edit uses E minor.

**Why this priority**: draft AC-3.

**Independent Test**: read back with and without one edit flag; diff the field lists; generate with the edit and read the song key.

**Acceptance Scenarios**:

1. **Given** "calm piano piece in D minor" and the key edit E minor, **When** read back, **Then** key is E minor, source edited, and tempo, metre, length, sections and instruments are identical to the unedited read-back.
2. **Given** the same edit on generate, **When** the song is written, **Then** its key is E minor.
3. **Given** a tempo, metre or length edit, **When** read back, **Then** only that field (and, for a length edit, the sections it determines) changes.

---

### User Story 3 - Equivalent phrasings read the same (Priority: P2)

"ninety BPM", "90 beats per minute", "ninety beats a minute" and "90 bpm" give the same tempo value and source; only the quoted span differs.

**Why this priority**: draft AC-4.

**Independent Test**: read back each phrasing pair and compare everything but the span text.

**Acceptance Scenarios**:

1. **Given** "house groove at ninety BPM" and "house groove at 90 beats per minute", **When** read back, **Then** the values and sources are identical field by field.
2. **Given** a number word with no tempo unit ("ninety people"), **When** read back, **Then** the tempo is not stated (preset default).

### Edge Cases

- Compound number words "one hundred twenty bpm", "two hundred and ten bpm" and "ninety-two bpm" are read; "one-twenty bpm" and "a hundred and twenty bpm" are not (the MG-886 number-word forms, values 10..999).
- A number word above 200 or below 40 is read and then clamped by the planner, which says so (existing rule).
- Words the compiler does not use are listed as unresolved (MG-2207 list).
- A brief with no recognised field: every field source default with the fallback preset named.
- `--read-back` without `--prompt` is refused with exit 2 and `--read-back needs --prompt`; nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The read-back MUST list exactly six fields in this order: tempo, key, metre, length, sections, instruments; each with its value, a source (stated, inferred, default, edited), the brief's text span when stated or inferred, and the preset id when default.
- **FR-002**: Fields the brief omits MUST be source default with the preset id named; a field is never shown stated without a span.
- **FR-003**: Number words (values 10 to 999, in the forms the MG-886 brief reader reads: "ninety", "fifty-four", "one hundred fifty-four", "two hundred and ten") followed by a tempo unit ("bpm", "beats per minute", "beats a minute") MUST state a tempo, with the words and unit as its span.
- **FR-004**: An edit of one field (tempo, key, metre or length) MUST change only that field to source edited, and the length edit also its sections; generation with the same edit MUST use the edited value.
- **FR-005**: Equivalent phrasings MUST give identical values and sources.
- **FR-006**: The read-back MUST write no file and contact no provider; it is offered on `midigenesis generate --prompt TEXT --read-back` (text) and with `--json` (schema `mg.brief_readback/1`); `--out` is not needed with `--read-back`, and `--out`/`--project` given with it are ignored with the notice `notice: --read-back writes no file; --out and --project are ignored`.
- **FR-007**: The read-back MUST list the unresolved words of the brief (the MG-2207 unsupported words).
- **FR-008**: Without `--read-back`, `generate` output is unchanged except for briefs that use number-word tempos, which now get the stated tempo (named in the report).

### Key Entities

- **Read-back field**: name, value (text), source, span (text, may be empty), preset (text, may be empty).
- **Read-back**: the six fields, the preset used, and the unresolved words.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the draft fixtures, 100% of fields have the expected value and source; 0 fields are stated without a span.
- **SC-002**: For each of the four edit kinds, the number of other fields whose value or source changes is 0 (sections excepted for a length edit).
- **SC-003**: For 4 equivalent tempo phrasings, the read-backs are identical apart from span text.
- **SC-004**: The read-back writes 0 files and makes 0 provider sends.
- **SC-005**: Planted faults are caught: a span dropped from a stated tempo fails backlog.mg3329.ac01_word_tempo_span; an edit that resets the tempo to default fails backlog.mg3329.ac03_edit_one_field.

## Assumptions

- The CLI route is the surface built here. The studio panel, the MCP tool and the `studio song create` read-back are a proposed split (they need the studio shell entries and the song-create flow); this is stated in the report.
- "Inferred" means a word that implied the value (tempo word, a length that sets the section count); "default" means the preset's value.
- Related pending MG-1054 labels tempo after generation; anchors MG-886 and MG-716 are passed and unchanged.
