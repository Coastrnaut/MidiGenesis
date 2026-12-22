# Feature Specification: MG-1290 Persist the musician's rights answer for imported material, apart from send consent

**Feature Branch**: `feat/spec-ahead-3` (spec directory `1290-mg-1290-privacy-provider-consent-store-and-dialog-musician-persist`)

**Created**: 2026-12-22

**Status**: Draft (specify step redone under the speckit-specify Skill call; the first draft was written before it)

**Input**: Ledger MG-1290 (CAP-0004; actor musician; artifact consent store and dialog; nearest MG-486, MG-179, MG-576,
MG-495, MG-1154). Acceptance: "Import third-party material; inspect send dialog and persisted grant. Plant a send-consent
scope labelled as proof of rights. Distinguish rights answer from permission to transmit. || Persist affirmative/negative
rights answers for imported material, reopen and read the recorded assertion alongside send scope. Plant a dialog that
asks but drops the answer on write."

**Context**: A song read from a MIDI file or a song text is imported material (MG-3449). Today the per-user consent store
records send consent (song scopes mock and replay; provider grants), and a provider grant may carry the rights statement
(MG-2530). A "no" is never stored, the answer lives only inside a send grant, and nothing shows the musician what they
said about their rights apart from what they allowed to be sent. This feature stores the rights answer, yes or no, as its
own record and shows it next to the send scope, so neither can be read as the other.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Does a stored rights answer change whether anything may be sent? → A: No. It is a record the musician can read
  back. Sending still follows the existing rules: send consent (MG-486), the grant's rights statement for imported
  material (MG-2530) and the per-send question (MG-3449). A stored "yes" never stands in for those, and a stored "no"
  is shown but does not change them.
- Q: Where does the import source come from? → A: From the song's metadata `source` (`smf-import` or
  `song-text-import`, the same rule as MG-3449's material check). It is never taken from a command flag, so an own song
  cannot be labelled as imported.
- Q: Does an edit to the song make the answer stale? → A: No. The answer is about the imported material of this song
  (project id, consent anchor and import source) and stays valid across edits. It is gone only when cleared, or for a
  new project id.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record a yes or no about the rights to imported material (Priority: P1)

For an imported song, the musician answers whether they have the rights to use and send this material. Both answers are
stored, with the statement version, who answered and when. A later answer replaces the earlier one. Own material has no
rights question.

**Why this priority**: Second acceptance clause ("persist affirmative/negative rights answers").

**Independent Test**: Import a song; record "no"; reopen the store; the answer reads "no". Record "yes"; reopen; it reads
"yes". A song of the person's own refuses the question.

**Acceptance Scenarios**:

1. **Given** an imported song, **When** the musician answers no, **Then** the store holds answer no for that song and its
   import source, and no send consent is created or changed.
2. **Given** the answer no, **When** the musician answers yes, **Then** the stored answer is yes (one record per song and
   source).
3. **Given** a song of the person's own, **When** a rights answer is recorded, **Then** it is refused and nothing is
   stored.

---

### User Story 2 - Read the rights answer next to the send scope (Priority: P1)

The consent view of a song lists the send scopes (and provider grants) and, separately, the rights answer for the song's
imported material: yes, no, or not answered. A send grant never shows as a rights answer, and a rights yes never shows as
a send grant.

**Why this priority**: First acceptance clause ("distinguish rights answer from permission to transmit") and the planted
fault ("a send-consent scope labelled as proof of rights").

**Independent Test**: An imported song with a recorded mock send scope and no rights answer reads "not answered" for
rights; with rights yes and no send scope it reads "not recorded" for every send scope.

**Acceptance Scenarios**:

1. **Given** send scope mock recorded and no rights answer, **When** the consent view is read, **Then** rights is "not
   answered".
2. **Given** rights yes and no send scope, **When** the consent view is read, **Then** every send scope is "not recorded".

---

### User Story 3 - The studio window's consent dialog asks and keeps the answer (Priority: P2, studio-window split)

For imported material, the window's consent dialog asks the rights question (default: not answered) and writes the
answer through the same store, yes or no, whether or not the person allows sending.

**Why this priority**: The dialog half of the acceptance; built as the studio-window split MG-1290-gui.

**Independent Test**: The dialog answered "no" and "Do not allow" leaves rights no and no grant; the planted dialog that
asks but writes nothing fails.

### Edge Cases

- A damaged or busy store: the answer is not recorded and the error is reported (fail closed; nothing is assumed).
- A song re-imported under a new project id: no inherited answer (the record is bound to the song's project id and
  consent anchor, as song grants are).
- A store file from an older build (no rights records) loads unchanged and reads "not answered" everywhere.
- An edit to the song keeps its answer (the answer is about the imported material, not one revision).
- Revoking all consent does not delete rights answers; rights answers are removed only by their own clear command.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The per-user consent store MUST hold rights answers as a separate kind of record: song (project id and
  consent anchor), import source, answer (yes or no), statement version, actor, time. At most one per song and source.
- **FR-002**: A rights answer MUST be recordable only for imported material, the import source read from the song's
  metadata `source` (never from a flag); own material is refused with nothing stored.
- **FR-003**: Recording, replacing or clearing a rights answer MUST NOT create, change or remove any send consent (song
  scopes or provider grants), and recording or revoking send consent MUST NOT change a rights answer.
- **FR-004**: The consent view (`studio consent show`) MUST list the rights answer for the song's import source as
  yes, no or not answered, in its own field apart from the send scopes and provider grants.
- **FR-005**: A send scope or grant MUST never be reported as a rights answer; with no rights record the view MUST say not
  answered even when send consent exists.
- **FR-006**: The command line MUST record (`studio consent rights --answer yes|no`) and clear (`--clear`) a rights answer
  for the song; `--dry-run` writes nothing.
- **FR-007**: The studio window's consent dialog MUST ask the rights question for imported material and write the
  answer, yes or no, through the same store (studio-window split MG-1290-gui).
- **FR-008**: Store files without rights records MUST load and save byte-for-byte as before when no rights answer is
  written; stored projects replay unchanged; send-consent decisions (MG-486, MG-2530, MG-3449) are unchanged.
- **FR-009**: Offline; no provider call in tests; no credentials, prompts or personal paths in the record; no metric or
  registry row (decision 325).
- **FR-010**: Test `backlog.mg_1290.ac01_rights_answer` MUST cover US1 and US2 and fail for both planted faults: a send
  scope reported as the rights answer, and a writer that asks but drops the answer.

### Key Entities

- **Rights answer**: song project id, consent anchor, import source, answer, statement version, actor, recorded time.

## Success Criteria *(mandatory)*

- **SC-001**: Yes and no answers both read back after reopening (2 of 2).
- **SC-002**: 0 send consent records change when rights answers are written or cleared, and 0 rights answers change when
  send consent is recorded or revoked.
- **SC-003**: Both planted faults fail the test.
- **SC-004**: An older store file is unchanged byte for byte after a load and a send-consent read.

## Assumptions

- The question text uses the MG-3449 statement `send-rights-v1`.
- The MG-2530 rights statement on a provider grant stays as it is; the new record does not replace it.
- Known limit: an older build that rewrites the store keeps only the lists it knows and so drops rights answers; the
  store schema id is not bumped, so older builds still read every grant.
- Size: about 3-4 hours with the dialog; split proposed: MG-1290a (store, CLI, view, test; ~2.5 h) and MG-1290-gui
  (dialog; ~1.5 h).
