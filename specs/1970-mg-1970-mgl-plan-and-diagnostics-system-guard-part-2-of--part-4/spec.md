# Feature Specification: MGL name validation — invisible code points and reserved names (MG-1970)

**Feature Branch**: `feat/spec-ahead-8` (ledger id MG-1970, group R7-G051 MGL)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-1970: MGL name validation. AC-5: a title with an invisible code point is refused naming the
code point, and an entry with a reserved name is refused by name with the song left intact (test mgl.name_validation;
fail: an invisible character is stored in a title)."

## Background

A song title can hold characters nobody sees: zero-width spaces, joiners, direction marks, a byte order mark in the
middle of the text. Two titles that look the same then differ, a search misses, and a file name made from the title
carries hidden bytes. Diagnostics already escape such characters when they print them (MG-166), but nothing stops one
from being stored. Separately, a plan may name a track, section, theme, phrase or harmony with a word the language and
its tools use for something else (for example a statement keyword), which makes the plan hard to read and edit.

## Clarifications

### Session 2026-12-22

Autonomous defaults (reversible decisions under the owner's standing rule; nobody was asked).

- Q: Which code points are invisible? → A: A fixed list in the contract: C0 and C1 controls other than tab and line feed,
  U+00AD soft hyphen, U+034F, U+061C, U+115F, U+1160, U+17B4, U+17B5, U+180E, U+200B..U+200F, U+202A..U+202E,
  U+2060..U+2064, U+2066..U+206F, U+3164, U+FEFF, U+FFA0, U+FE00..U+FE0F (variation selectors) and U+E0000..U+E007F
  (tags). Ordinary spaces are not invisible.
- Q: Which names are reserved? → A: The MGL statement keywords exactly as the language writes them (upper case: `SECTION`,
  `TRACK`, `KEY`, ...), and, in the JSON form, any name starting with `id:` (the track text form `id:<n>` of MG-3580).
  The list is fixed in the contract and versioned with it.
- Q: How do old `.mgl` files keep loading unchanged? → A: The rules refuse at the moment something is stored: a workspace
  commit (manual edit, MGL apply, AI plan adoption, CLI and MCP edits all go through the one commit path). A title or
  name that is already in the parent revision is kept and not refused, so an old song is never locked out. Reading a plan
  file (`mgl validate`, `mgl compile`) gives warnings with the same codes and loads the plan as before; its compiled song
  is byte-identical.
- Q: Is this a grammar change? → A: No. Parsing accepts exactly what it accepted before, so by the versioning contract
  (docs/mgl/grammar/versioning.md, "limit added ... can refuse documents that were valid" is breaking) the rule is kept
  out of the parser: it refuses only at commit and warns on read. The new codes are an editorial addition to the grammar
  description's codes; no grammar or schema revision is bumped, and the version-corpus checks prove every corpus
  document keeps its outcome and song hash.
- Q: What does "the song left intact" mean? → A: A refused commit changes nothing: same revision, same plan, same notes,
  and the refusal names the code point (as U+XXXX with its name) or the reserved name and the entry it was given to.
- Q: Is a reserved name compared without letter case? → A: No (clarify session): a lower-case word such as `rhythm`,
  `key` or `note` is an ordinary name, because AI plans and old songs use such words for tracks and a case-blind rule would
  refuse them. Only the exact upper-case keyword is reserved.
- Q: Is a fix offered? → A: Yes: for an invisible code point, a fix that deletes it; for a reserved name, none (the author
  picks a new name), only a hint.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hidden character in a title is refused (Priority: P1)

An author pastes a title that carries a zero-width space and commits it. The commit is refused, naming U+200B ZERO WIDTH
SPACE and its position; the song is unchanged.

**Why this priority**: It is the ledger's failure case.

**Independent Test**: `mgl.name_validation` — commit a planted plan whose title holds U+200B to a workspace song.

**Acceptance Scenarios**:

1. **Given** a song at revision r, **When** a plan titled "Night​Drive" is committed, **Then** it is refused with
   `mgl.name.invisible_code_point` naming U+200B and the song stays at revision r.
2. **Given** the same title, **When** `midigenesis mgl validate` reads the file, **Then** it prints the same code as a
   warning with a fix that deletes the character, and exits as before.
3. **Given** a song whose stored title already holds U+200B (from before this rule), **When** a plan with the same title
   and other changes is committed, **Then** the commit is accepted.

---

### User Story 2 - A reserved name is refused by name (Priority: P1)

An author adds a track named `SECTION`. The commit is refused, naming the track and the reserved word; the song is
unchanged.

**Why this priority**: Same rule family, same commit path.

**Independent Test**: `mgl.name_validation` — commit a planted plan with a new track named `SECTION` and one named `id:3`.

**Acceptance Scenarios**:

1. **Given** a song without such a track, **When** a plan adding track `SECTION` is committed, **Then** it is refused
   with `mgl.name.reserved` naming `SECTION` and the entry kind "track", and nothing changes.
2. **Given** an old plan file that names a section `Verse` and a track `bass`, **When** it is loaded, **Then** nothing is
   reported (ordinary names are not reserved).
3. **Given** an old song that already has a track named `SECTION`, **When** another change is committed, **Then** it is
   accepted.

### Edge Cases

- A title made only of invisible code points is refused and the message names the first one and the count.
- Several invisible code points: one diagnostic per code point kind, each with its first position, bounded by the
  diagnostic bound.
- A tab inside a title is not invisible (it is already refused or kept by the existing title rules unchanged).
- Only the exact upper-case keyword is reserved: `Section` and `section` are ordinary names.
- JSON-form plans follow the same rules as text plans.
- Every version-corpus document keeps its outcome and song hash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A commit whose plan title contains a code point from the invisible list MUST be refused with
  `mgl.name.invisible_code_point` ("invisible code point"), naming each code point as U+XXXX with its Unicode name and
  first position, unless the parent revision's title is identical.
- **FR-002**: A commit whose plan gives a track, section, theme, phrase, harmony or patch a reserved name MUST be refused
  with `mgl.name.reserved` ("reserved name"), naming the name and the entry kind, unless the parent revision already has
  that entry with that name.
- **FR-003**: A refused commit MUST leave the song unchanged (revision, plan and notes).
- **FR-004**: Reading a plan file MUST report the same codes as warnings and MUST NOT change what is loaded or compiled.
- **FR-005**: The invisible-code-point diagnostic MUST offer a fix that deletes the code points; the reserved-name
  diagnostic MUST give a hint only.
- **FR-006**: Both codes MUST be registered in the diagnostic code registry with their names.
- **FR-007**: Parsing MUST accept exactly what it accepted before (no grammar or schema revision); the version-corpus
  checks MUST pass with every document's outcome and song hash unchanged.
- **FR-008**: The invisible list and the reserved list MUST be fixed in the contract.

### Key Entities

- **Name finding**: code, entry kind (title, track, section, theme, phrase, harmony, patch), name, code point(s) and
  positions, severity (error at commit, warning on read).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 commits store a title with a listed invisible code point that was not already in the parent's title.
- **SC-002**: 100% of planted reserved names in new entries are refused by name; the song is unchanged in each case.
- **SC-003**: 100% of the version-corpus documents keep their outcome and song hash.

## Assumptions

- Every store of a plan goes through the one workspace commit path (single compile path `ws::compilePlan`).
- Out of scope: track names edited directly on the song's notes view (not plan entries) and project file names.
- No corpus document uses a reserved name or an invisible code point; the corpus check confirms this, and if one does, it
  stays readable (warnings only) and the finding is recorded in research.md.
