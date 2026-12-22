# Feature Specification: Find and erase personal words in the prompt history beyond ASCII, with a match preview (MG-1298)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1298-mg-1298-privacy-provider-proposal-review-musician-measure`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1298 (CAP-0012, unit CX013-0205), actor musician, artifact "proposal review", action measure; started
under owner decisions 311 and 323. Acceptance: "Seed case variants beyond ASCII and duplicate history entries, preview
matches, erase, compare workspace note events before and after. Plant ASCII-only search." It extends the passed MG-450
prompt history, whose search ignores letter case for ASCII letters only.

**Name note**: the ledger names the artifact "proposal review"; the acceptance text describes the prompt history (the
musician's own requests behind the proposals they review). Following the brief's rule, this spec follows the
acceptance text. Test name from the ledger source CAP-0012: `backlog.cap_0012.ac01_history_erase_beyond_ascii`.

**Shared with**: MG-1297 and MG-1299 (same "proposal review" area; MG-1297 revises failed revision requests, MG-1299
presents a length-stop failure with Retry). This feature touches only the prompt history, not revision requests.
MG-1328 owns the shared letter-case folding helper this feature uses.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does the wider letter-case rule replace the existing history search everywhere, or only the erase preview? → A: It
  replaces the MG-450 search rule everywhere (the history panel's search, the preview and reuse lookups); every former
  match still matches, so nothing found before is lost.
- Q: What does the preview show of each entry? → A: Its time, source, branch, duplicate mark and the first 80
  characters of its description (the person's own words, shown on their screen only, never logged or stored again).
- Q: How is "the history changed since the preview" detected? → A: The preview carries a fingerprint of the matched
  sequence numbers; the erase recomputes the matches inside its own write step and refuses with
  `composer.history.stale` when the fingerprint differs.
- Q: Is the erase all or nothing? → A: Yes; every previewed entry is erased in one write step, or none is (a storage
  failure erases nothing).
- Q: Are entries recorded by reuse treated differently? → A: No; an entry made by reusing an earlier request is its own
  entry and is matched and erased like any other.

## Background

The musician's requests are kept in the song's prompt history (MG-450). A musician who typed a person's name, a place or
another private word into some requests wants to find every request with that word and erase them. Today the search
ignores letter case only for A-Z, so "Zoë", "ZOË" and "zoë" are different words to it, and "Ålesund" typed once as
"ÅLESUND" is missed. Each entry also has to be erased one at a time, with no view of what will go. A missed entry keeps
the private word in the song file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Search finds letter-case variants beyond ASCII (Priority: P1)

The musician searches the history for a word. Entries whose words differ from the search only in letter case are found,
for letters beyond A-Z too (accented Latin letters, Greek, Cyrillic).

**Why this priority**: a privacy erase is only as good as the search that selects it.

**Independent Test**: a workspace with entries containing "Zoë", "ZOË", "zoë", "Ålesund", "ÅLESUND" and an unrelated
entry; searching "zoë" finds exactly the three Zoë entries, searching "ålesund" exactly the two Ålesund entries.

**Acceptance Scenarios**:

1. **Given** entries with "Zoë", "ZOË" and "zoë", **When** the musician searches "ZOË", **Then** all three are found.
2. **Given** an entry with "Ålesund" and one with "ÅLESUND", **When** searching "ålesund", **Then** both are found.
3. **Given** an entry with "Straße", **When** searching "STRASSE", **Then** it is not found (one letter is never matched
   to two letters); searching "straße" finds it.
4. **Given** the MG-450 ASCII examples ("STRINGS" finds "strings"), **When** they are searched, **Then** the results are
   the same as before.

---

### User Story 2 - Preview every match, then erase exactly those (Priority: P1)

Before erasing, the musician sees the list of matching entries: when each was made, its source and its branch, and the
number of entries, duplicates included (two identical requests are two entries). Erasing removes exactly the previewed
entries in one step. If the history changed between the preview and the erase, nothing is erased and the musician is
asked to preview again.

**Why this priority**: the acceptance asks for "preview matches, erase".

**Independent Test**: the seeded workspace with two identical "Zoë" entries; the preview lists 4 matches (two of them
duplicates); erasing them leaves 4 erased markers, and a new search for "zoë" finds nothing.

**Acceptance Scenarios**:

1. **Given** a search with matches, **When** the musician asks for the erase preview, **Then** it lists every match
   with its time, source and branch, the count, and marks entries whose stored request is identical to another listed
   one as duplicates; nothing is changed.
2. **Given** the preview, **When** the musician confirms the erase, **Then** every previewed entry is erased in one
   step, each keeps a dated marker, and the notice says earlier copies may remain in checkpoint drafts, backups and
   exported archives.
3. **Given** a preview, **When** a new entry that matches is recorded before the musician confirms, **Then** the erase
   is refused, nothing is erased, and the musician is told to preview again.
4. **Given** the erase, **When** an agent asks for it, **Then** it is refused; only the person erases.

---

### User Story 3 - The song's music is untouched (Priority: P1)

After the erase, every note of every version on every branch, and every workspace record other than the erased history
entries, is exactly as before.

**Why this priority**: the acceptance asks to "compare workspace note events before and after".

**Independent Test**: list every note (track, pitch, start, length, velocity) of every stored version and every
workspace record other than the history entries before and after the erase; the lists are identical.

**Acceptance Scenarios**:

1. **Given** a song with three branches and several versions, **When** matches are erased, **Then** the note list of
   every version and every non-history record is byte-identical before and after.
2. **Given** the erase, **Then** no version, branch head, candidate, proposal, decision, audit row or transcript is
   added, changed or removed.

---

### User Story 4 - An ASCII-only search is caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a planted search that ignores letter case for A-Z only, **When** it is run on the seeded workspace,
   **Then** it misses at least one variant ("ZOË" for "zoë") and the check detects that the erase left a private word
   in the history, failing the plant.

### Edge Cases

- Search text over 200 bytes, with control characters or invalid UTF-8: refused as in MG-450; nothing is listed.
- An empty search lists every readable entry for viewing but never selects them for erasing: the erase preview needs at
  least one letter or digit in the search text (refused with `composer.history.query`).
- Already erased entries never match and are never listed again.
- Unreadable entries (a stored request that cannot be read) are listed in the preview as "unreadable, not searched"; they
  are not erased by a search erase (erasing them one by one stays available).
- A precomposed letter and its decomposed spelling (é and e + combining accent) do not match each other (no
  normalization); the preview cannot show what it did not match, so the notice names this limit.
- A read-only workspace refuses the erase; nothing is written.
- More than 5000 matches cannot happen (the history holds at most 5000 entries).
- A preview that matched 0 entries cannot be erased (refused with `composer.history.empty`; nothing to erase).
- Older workspaces (written before this feature) are searched and erased with the same rules; nothing new is stored, so
  there is no migration.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: History search MUST ignore letter case by one-to-one letter-case folding for Latin, Greek, Cyrillic and
  Armenian letters (U+0000..U+058F), in the description and the structured fields; letters of other scripts compare
  exactly; every match of the MG-450 ASCII rule MUST still match.
- **FR-002**: The person MUST be able to ask for an erase preview of a search: every readable matching entry with its
  time, source, branch and the first 80 characters of its description, the count, duplicate marks and the unreadable
  entries not searched; the preview MUST change nothing.
- **FR-008**: The wider letter-case rule MUST apply to every history search (panel search, preview), not only the
  erase preview.
- **FR-003**: The person MUST be able to erase exactly the entries of a preview in one step; each erased entry keeps a
  dated marker, its text and fields are removed from the workspace, and a notice names the copies that may remain.
- **FR-004**: The erase MUST be all or nothing and MUST be refused, erasing nothing, when the current matches of the
  search differ from the previewed entries (`composer.history.stale`), when the preview is empty, when the search has no letter or digit, for an agent, and for a
  read-only workspace.
- **FR-005**: The erase MUST leave every version, branch head, note, candidate, proposal, decision, audit row and
  transcript unchanged.
- **FR-006**: Search, preview and erase MUST NOT contact any provider or the network.
- **FR-007**: The check MUST include the planted ASCII-only search and MUST fail if that plant is not detected.

### Key Entities

- **Erase preview**: the search text, the matching entries (sequence, time, source, branch, duplicate mark), the
  unreadable entries not searched, the count and a fingerprint of the matched sequence numbers.
- **Search erase**: the preview it erases (by fingerprint), the person, the time, the notice.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the seeded history, the search finds 100% of the letter-case variants and 0 unrelated entries.
- **SC-002**: After the erase, a new search for the word finds 0 entries, and 0 stored history texts contain it in any
  letter case.
- **SC-003**: The note list of every version and every non-history workspace record are identical before and after
  (0 differences).
- **SC-004**: The planted ASCII-only search is detected in 100% of runs.
- **SC-005**: Preview and erase over a full history of 5000 entries each finish in under 2 seconds.

## Traceability

- Acceptance "case variants beyond ASCII" → User Story 1, FR-001, SC-001. "duplicate history entries, preview matches,
  erase" → User Story 2, FR-002..FR-004, SC-002, SC-005. "compare workspace note events" → User Story 3, FR-005,
  SC-003. Plant → User Story 4, FR-007, SC-004. Offline → FR-006. FR-008 → User Story 1, SC-001.

## Assumptions

- "Workspace note events" means the notes of every stored version and the workspace's own records; erasing history
  entries is the only change allowed.
- "Duplicate history entries" are entries whose stored request is identical; each is its own entry and each is erased.
- The studio window's history panel gets the preview and the erase button through a GUI split (studio window slot);
  this feature delivers the core search, preview and erase.
- No carried rows are merged into this item.
