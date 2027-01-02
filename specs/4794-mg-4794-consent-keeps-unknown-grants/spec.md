# Feature Specification: A consent update keeps what this version doesn't know

**Feature Branch**: `feat/small-s2-cost-consent`

**Created**: 2027-01-01

**Status**: Draft (the code was written before this revision of the spec)

**Input**: MG-4794: "A consent update keeps grants and answers this build doesn't know." Two versions of the program share one consent file. When the older one stored anything, it dropped every entry and field of the newer one. Ruling 650 adds the acceptance of MG-5432: an older program never drops unknown fields, tested with the fields place, file, rights_answers and after. Acceptance: (1) after an update that does not concern them, an unknown grant, an unknown "no" and every unknown field are still stored, and a file without any keeps its bytes; (2) taking back everything removes every grant, also unreadable ones, and taking back one consent removes the unreadable grant for the same provider, address and model; (3) a new yes or answer replaces every entry for the same thing with all its fields.

## Clarifications

### Session 2027-01-01

6 questions. Answered with the default that is easiest to change back; no person was asked.

- Q: Does an entry that this version can't read count as consent? → A: Never. It is only kept.
- Q: What is "the same thing" for an entry that can't be read? → A: The same provider, address and model for a grant, whatever its kind; the same song and source for an answer; the same song, place and file for a song's consent.
- Q: Can programs that are already installed be repaired? → A: No. From this version on, fields that come later are safe.
- Q: A field that this version knows, but in a form it can't use (for example a text version that is a word)? → A: Kept, like an unknown field, as long as the entry itself can be read. Otherwise the whole entry is kept as unreadable.
- Q: An unreadable "no" names the same provider, address and model as a consent that is taken back. Does it stay? → A: No, it goes too: this version can't tell a refusal from a consent in a form it doesn't know. Without the entry the person is asked again, which is the safe side.
- Q: Does the person see anything of this? → A: No. There is no new text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing of a newer version is lost (Priority: P1)

A person uses a newer and an older version side by side. They give a consent in the older one. The consents and refusals of the newer one are still there.

**Why this priority**: a lost refusal is a privacy fault, and a lost consent is asked again.

**Independent Test**: a file with unknown entries and fields, two updates that don't concern them.

**Acceptance Scenarios**:

1. **Given** entries of the consents, import marks and rights answers that this version can't read, **When** it stores another consent, **Then** they are all still in the file with the same content.
2. **Given** unknown fields in entries it can read, and unknown parts of the file, **When** it stores another consent, **Then** they are still there.
3. **Given** a file without anything unknown, **When** it is stored, **Then** its bytes are as before this feature.

---

### User Story 2 - A new decision replaces the old one completely (Priority: P1)

**Why this priority**: a person who takes a consent back must not leave a copy of it for the newer version.

**Independent Test**: consent, answer and withdrawal for a thing that an unreadable entry names.

**Acceptance Scenarios**:

1. **Given** an unreadable entry for a provider, address and model, **When** the person gives consent for the same three, **Then** only the new entry is left, without the old one's fields.
2. **Given** the same, **When** the person takes that consent back, **Then** the unreadable entry is gone too, and others stay.
3. **Given** any entries, **When** the person takes back everything, **Then** no consent is left, also none that can't be read; answers, import marks and unknown parts of the file stay.
4. **Given** an unreadable answer for a song and source, **When** the person answers again or clears the answer, **Then** the unreadable one is gone.

### Edge Cases

- The list of answers itself has another form than a list: it is kept by updates of consents. Storing or clearing an answer is refused with the existing message that the file can't be written, and the file keeps its bytes (ruling 659). The person is asked again, because no answer can be read.
- An unreadable consent of a song whose place has another form: kept, also when the person consents for the same song here, because this version can't tell that it is the same place.
- An entry that is not a record at all (plain text, a number): kept.
- The withdrawal was noted but the file was busy: the unreadable entry stays until the next withdrawal; this version never uses it.
- A file that is damaged as a whole: refused as today, nothing is written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An update MUST keep every entry of the three lists that it can't read, every unknown field of an entry it can read and every unknown part of the file, with the same content, unless the update concerns that entry.
- **FR-002**: Nothing that can't be read may count as consent, as an answer or as an import mark.
- **FR-003**: A new consent or answer MUST replace every entry for the same thing, also an unreadable one, with all its fields.
- **FR-004**: Taking back one consent MUST also remove unreadable grants for the same provider, address and model. Taking back all MUST remove every grant.
- **FR-005**: Taking consent back MUST leave answers, import marks and unknown parts of the file.
- **FR-006**: A file without anything unknown MUST keep its bytes as today.

### Key Entities

- **Entry that can't be read**: kept whole, never used.
- **Unknown field**: kept beside the entry or the file it came from.
- **The same thing**: see Clarifications; decides what a new decision replaces.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After two updates in a row, 100% of the unknown entries, fields and parts of the test file are there with equal content.
- **SC-002**: After a withdrawal, 0 entries for that thing are left.
- **SC-003**: A file without anything unknown is the same byte for byte as the one that was written before this feature.

## Assumptions

- Built on MG-4365 (the record of withdrawals), MG-4353 and MG-4218 (the song's place), all on main.
- The order of entries in the file may change: unreadable ones stand after the others.
- The consent for Claude Code is not kept in this file, so taking it back is not part of this feature.
- Entries hold no keys. Nothing is sent anywhere.
