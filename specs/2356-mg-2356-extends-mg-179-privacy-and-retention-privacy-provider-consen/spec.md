# Feature Specification: MG-2356 Privacy notice tied to the current policy, the rights condition and the sent song parts

**Feature Branch**: `feat/r7-g009-privacy` (spec folder `2356-mg-2356-extends-mg-179-privacy-and-retention-privacy-provider-consen`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2356 (extends passed MG-179 Privacy and retention). AC-1: the privacy notice must be shown to derive from the current policy (staleness check). AC-2: the creator-rights condition for imported material is stated in the notice. AC-3: the notice's composition statement is certified against the parts of the musical summary actually sent. Tests backlog.mg2356.ac01..ac03 with planted faults."

**Dependency**: MG-179 (privacy and retention, passed), MG-591 (what is sent and to whom: the privacy notice), MG-2480 (rows read from the sent content), MG-3449 (send rights for imported material).

## Clarifications

### Session 2026-12-22

- Q: Which inputs does the staleness check compare? → A: Every input of the notice (provider, remote, destination, model, policy, transcripts, local server log, statistics-only tools, imported material); the shown notice is compared with the notice rebuilt from the current inputs by line id, text and sent flag, plus the retention facts.
- Q: How does the composition certification read the summary parts? → A: From the MG-2480 summary rows over the musical summary actually built (minimalScoreContext); each row field maps to the words the composition line must contain (tempo, meter, key, sections, chords, per-track role/notes/range), and the title row to the title line saying "Sent".
- Q: Where does the rights line go and does it count as sent? → A: Directly after the composition line, id `send_rights`, sent flag false (it states a condition, not content); only with the imported flag and a sending provider.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The notice always matches the current sharing settings (Priority: P1)

The musician turns on "share the song title" in the AI settings. The privacy notice they read must now say that the title is
sent. If a screen still shows a notice built from the earlier settings, the program can tell that it is out of date and which
lines differ, so it is refreshed before the musician relies on it.

**Why this priority**: a notice that describes an older setting misleads the musician about what leaves the computer.

**Independent Test**: Build a notice, change each sharing setting in turn, and ask whether the old notice is still current: it
is not, and exactly the lines for that setting are named. With no change, the notice is current.

**Acceptance Scenarios**:

1. **Given** a notice built with the title withheld, **When** the policy now shares the title, **Then** the check names the
   `title` line as out of date and no other line.
2. **Given** a notice and the same policy, **When** the check runs, **Then** it reports the notice as current.
3. **Given** each setting that the notice describes (title, track names, listed secrets, listed personal terms, summary limit,
   message limit, raw media, transcripts, provider, destination, model), **When** only that setting changes, **Then** the check
   names the matching lines.

---

### User Story 2 - The notice states the rights condition for imported material (Priority: P1)

When the song came from a MIDI file or a song text (imported material), the notice says what is enforced today: an AI
action (MG-3449) asks the musician to confirm they may send it before it sends it, and other AI requests do not ask this
yet (a later id covers every route, with a grant tied to the song). For the musician's own songs, the notice is unchanged.

**Why this priority**: the training wording is generic; the musician also needs to see the condition that protects other
creators' work before anything is sent.

**Independent Test**: Build the notice for an imported song and for an own song; only the first carries the rights line; a
notice for an imported song without that line is flagged.

**Acceptance Scenarios**:

1. **Given** imported material and a provider that sends, **When** the notice is built, **Then** it has a `send_rights` line
   saying an AI action asks the musician to confirm before it sends the material and other AI requests do not ask yet.
2. **Given** the musician's own song, **When** the notice is built, **Then** it is identical to the notice before this feature.
3. **Given** offline mode, **When** the notice is built for imported material, **Then** it carries no rights line (nothing is sent).

---

### User Story 3 - The notice names every part of the song that is sent (Priority: P1)

The notice's composition line lists what the musical summary carries (tempo, metre, key, sections, chords, track summaries).
That line is certified against the summary actually built for the song: every part the summary carries is named in the notice.

**Why this priority**: redaction tests show what is removed, not that the notice discloses what is sent.

**Independent Test**: Build the summary for songs with and without chords, titles and tracks; every part present in the summary
is named in the composition line; a notice whose composition line leaves a sent part out is flagged with that part.

**Acceptance Scenarios**:

1. **Given** a song with sections, chords and tracks, **When** the summary and notice are built, **Then** no sent part is
   missing from the composition line.
2. **Given** a notice whose composition line no longer names chords, **When** it is certified against a summary with chords,
   **Then** `chords` is reported missing.
3. **Given** the title is shared, **When** certified, **Then** the title part is covered by the notice's title line.

### Edge Cases

- A notice with lines in a different order but the same text is still current (lines are matched by their stable ids).
- A notice that lacks a line the current policy produces, or has a line it no longer produces, is out of date with that id.
- Retention facts (source, date, facts) are part of the comparison: a changed provider changes them.
- An empty summary (offline) has nothing to certify; the check passes.
- The checks only read; they never change the policy, the song, stored transcripts or any musical work.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST compare a shown notice with the notice rebuilt from the current inputs and return the ids of
  every line whose text or sent flag differs, is missing or is extra, plus `retention_facts` when the retention facts,
  source or date differ and `recipient_header` when the recipient or the leaves-this-computer flag differs; an empty result
  means current.
- **FR-002**: The notice MUST carry a `send_rights` line when, and only when, the material is imported and the provider sends;
  its text says that an AI action asks the musician to confirm they may send imported material (from a MIDI file or a
  song text) before it sends it, and that other AI requests do not ask this yet; it never promises more than the send
  paths enforce; it follows the `score_context` line and its sent flag is false.
- **FR-003**: Without the imported-material flag (its default), the notice MUST be byte-identical to the notice before this
  feature.
- **FR-004**: The system MUST certify a notice against a musical summary text and return every summary part (MG-2480 row
  field) that the notice does not name: tempo, meter, key, sections, chords and track summaries by the composition line
  (`score_context`), the title by the `title` line saying it is sent. Gaps are reported by the MG-2480 field names
  `tempo`, `metre`, `key`, `title`, `sections`, `chords` and `track_summaries`.
- **FR-005**: CTest `backlog.mg2356.ac01` (US1), `backlog.mg2356.ac02` (US2) and `backlog.mg2356.ac03` (US3) MUST prove the above
  on synthetic songs and policies with no provider, no key and no network, each rejecting a planted fault (stale notice;
  imported material without the rights line; composition line missing a sent part) and printing `planted fault (...): caught`.
- **FR-006**: The checks MUST NOT write anything; retention, deletion and stored musical work are untouched.
- **FR-007**: Consent before the first call, the MG-3449 confirmation, the announced offline fallback and the no-resend rule
  are unchanged; this feature adds no send path and never switches providers.

### Key Entities

- **Notice line**: stable id, one sentence, whether it describes something that leaves the program.
- **Staleness result**: the ids of lines that differ (empty = current).
- **Disclosure gap**: a summary part that is sent but not named by the notice.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 11 settings named in US1/AC3, changing it alone makes the old notice out of date with at least the
  matching line (11 of 11); with no change, 0 lines differ.
- **SC-002**: Own-song notices are identical before and after this feature for every provider kind (4 of 4).
- **SC-003**: For the fixture songs, 0 sent summary parts are missing from the notice; the planted gap is reported (1 of 1).
- **SC-004**: All three planted faults are caught (3 of 3); 0 network connections and 0 keys read.

## Assumptions

- "Imported material" is the MG-3449 definition (song metadata `source` = `smf-import` or `song-text-import`); the caller sets
  the flag from it, as the send-rights check does.
- The training wording remains the provider's documented retention facts (MG-179); no new provider claim is added.
- The notice screens in the studio window are owned by another slot; refreshing them with the staleness check is a
  proposed split. This id delivers the checks and the rights line.
- Synthetic fixtures are not evidence of any real run.
