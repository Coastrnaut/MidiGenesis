# Feature Specification: Flag personal details in the free-text brief before sending

**Feature Branch**: `feat/r7-g005-privacy` (spec folder `specs/3450-mg-3450-brief-personal-data-flag`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-3450: Flag personal details in the free-text brief before sending. Scope: consent
pipeline payload review. AC-1: before a send, the free-text brief is scanned for personal details (names, health,
places) and each finding is shown with a sanitise suggestion; the person can edit, keep or cancel. AC-2: offline test
fixtures with planted personal details are flagged and a clean brief is not; no detail is logged unredacted." Owner
decision 2026-12-12 ~13:03 EST (RP-743 A), started under owner decisions 311 and 323 (group R7-G005).

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md "work autonomously"): each answer is the recommended default, recorded as a reversible lead
decision.

- Q: When the person keeps a sentence for the AI brief, is the question asked again for the Write send of the same
  sentence? → A: No. A Keep covers that exact sentence (its sha256) for the rest of the run; a changed sentence is asked
  about again.
- Q: Which cues mark a name, so that song titles are not flagged? → A: A capitalised word or two after a relationship
  word ("my sister", "my friend", "my son", "my wife", "my late father" and the like), after "named", or after a title
  ("Mr", "Mrs", "Ms", "Dr"); "called" is not a cue (it names songs and sections).
- Q: Where is the review written down? → A: On the run's step row of the send: the count per kind and the choice
  ("kept"), never the words; a sentence with no findings adds nothing, so its rows stay as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See personal details before the brief is sent (Priority: P1)

A person types a free-text brief (the sentence of the studio's Brief window) such as "a slow ballad for my sister Maren
Holloway, who is recovering from chemotherapy, to play at 14 Larkspur Lane". Before either AI send that carries the
sentence (the AI brief or Write), the studio lists what looks like a personal detail: each finding names its kind (a
name, a health detail, a place, contact details), the words found and a suggested neutral replacement such as
"[a name]". The person then chooses: Keep (send the sentence exactly as written), Sanitise (send it with only the flagged
words replaced by the suggestions), Edit (go back and change the sentence themselves) or Cancel (send nothing).

**Why this priority**: it is the whole promise: personal details never leave the computer without the person seeing
them and choosing.

**Independent Test**: with a scripted mock transport, prepare a brief send for a sentence with planted made-up details,
answer Keep: one send happens and its text is byte-identical to the sentence's interpreter text; answer Sanitise: one
send happens and only the flagged spans are replaced; answer Cancel: zero sends.

**Acceptance Scenarios**:

1. **Given** a sentence with a planted name, health detail, place and e-mail address, **When** the person prepares the AI
   brief or Write, **Then** each finding is shown with its kind, the words and a suggestion before anything is sent.
2. **Given** findings are shown, **When** the person chooses Keep, **Then** the sent text is byte-identical to the
   prepared text.
3. **Given** findings are shown, **When** the person chooses Sanitise, **Then** the sent sentence differs from the
   original only at the flagged spans, each replaced by its suggestion, and the brief editor's sentence shows the same
   replacement.
4. **Given** findings are shown, **When** the person chooses Edit or Cancel (or closes the question), **Then** nothing is
   sent and the sentence is unchanged; Edit puts the focus back in the sentence.

---

### User Story 2 - A clean musical brief is not interrupted (Priority: P1)

A brief that holds only musical words ("a funk groove in E minor at 104 BPM with slap bass and a horn break in the
bridge") is not flagged, so the send flows exactly as it did before this feature.

**Why this priority**: false alarms on every musical brief would teach people to click Keep blindly.

**Independent Test**: the clean fixture set yields zero findings, and the send text and records are byte-identical to
those of the same send before this feature.

**Acceptance Scenarios**:

1. **Given** each brief of the clean fixture set, **When** it is scanned, **Then** there are zero findings and no question
   is shown.

---

### User Story 3 - Every send refuses an unreviewed brief (Priority: P2)

The step that sends a prepared brief or write checks the review itself: a prepared send whose sentence has findings and
carries no recorded choice for that exact text is refused before any transport call. This guards against a caller that
forgets to ask.

**Why this priority**: defence in depth, as MG-3449 does for imported material.

**Independent Test**: give a prepared send with findings and no choice to the brief send and to the write send with a
counting mock transport: each refuses with `brief.personal_unreviewed` and the transport counts zero calls. Planting the
check out makes the test fail.

**Acceptance Scenarios**:

1. **Given** a prepared send with findings and no choice, **When** it is sent, **Then** it is refused with
   `brief.personal_unreviewed` and the transport is not called.
2. **Given** a choice recorded for a different text, **When** the send is made, **Then** it is refused the same way.

---

### User Story 4 - Logs never hold the detail (Priority: P2)

Status lines, run records and log lines about the review hold only counts and kinds ("2 personal details: name 1,
health 1; kept"), never the words found.

**Independent Test**: for the planted fixtures, the review's log line and the run's recorded review contain none of the
planted words.

### Edge Cases

- The same detail appears twice: two findings, both replaced on Sanitise.
- Findings overlap (a place inside a name phrase): the longer span wins; spans never overlap.
- A musical word that is also a name or place pattern ("Detroit techno", "Memphis soul"): a genre word next to a place is
  not flagged when it is on the genre list; otherwise it may be flagged and the person can Keep.
- After Sanitise, the sanitised sentence is scanned again: placeholders are never flagged, so it carries no findings.
- After Edit, the person's new sentence is scanned again at the next prepare.
- The sentence is empty or over the length limit: the existing `brief.sentence` refusal comes first.
- The offline (no AI) path sends nothing, so it asks nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before an AI brief send or a Write send is shown for confirmation, the system MUST scan the person's
  sentence for personal details of four kinds: name (one or two capitalised words after a relationship cue such as "my
  sister" or "my friend", after "named", or after a title "Mr", "Mrs", "Ms", "Dr"; "called" is not a cue), health (a medical condition, treatment or diagnosis word), place (a street address, or a capitalised place
  after "live(s) in", "living in", "born in", "from my home in"), contact (an e-mail address or a phone number of 7 or
  more digits).
- **FR-002**: Each finding MUST carry its kind, its byte span in the sentence, the words found and a suggestion: "[a
  name]", "[a health detail]", "[a place]", "[contact details]". Spans are sorted and never overlap.
- **FR-003**: When there are findings, the studio MUST show them (kind, words, suggestion) and ask the person to choose
  Keep, Sanitise, Edit or Cancel. The default and the Escape answer is Cancel; closing the question counts as Cancel.
  The question says that the check looks for common cues only and can miss a detail, and that the outbound text is
  still shown before the send.
- **FR-004**: Keep MUST send the prepared text byte-identical. Sanitise MUST replace exactly the flagged spans by their
  suggestions, prepare the send again from the sanitised sentence and put that sentence in the editor. Edit and Cancel
  MUST send nothing and leave the sentence unchanged.
- **FR-005**: The person's choice MUST be bound to the sha256 of the sentence it was made for. The brief send and the
  write send MUST refuse a prepared send whose sentence has findings unless it carries a Keep choice for that sentence's
  sha256, with `brief.personal_unreviewed`, before any transport call. A Keep covers that sentence for the rest of the
  run (the Write of a kept sentence is not asked again).
- **FR-007a**: The run's step row of a reviewed send MUST record the review as the count per kind and the choice; a
  sentence with no findings adds nothing to the row.
- **FR-006**: A sentence with no findings MUST send exactly as before this feature: no question, the same text, the same
  run records.
- **FR-007**: Log lines, status lines and run records about the review MUST hold only the count per kind and the choice,
  never the words found.
- **FR-008**: The system MUST NOT resend, alter or sanitise a sentence by itself, and MUST NOT switch to another route or
  offline in place of a refused send.
- **FR-009**: The scan is local and offline: no network, no provider and no file is read.
- **FR-010**: The question MUST be reachable from the keyboard (one button per choice, Escape for Cancel) and carry an
  accessible name; it adds no new Alt shortcut.

### Key Entities

- **Personal finding**: kind, span, words, suggestion.
- **Brief review**: the sentence's sha256 and its findings.
- **Review choice**: Keep, Sanitise, Edit or Cancel, bound to the sentence sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted fixture (at least 8, all made-up details, each kind at least twice) is flagged with the
  planted kind; 0 findings over the clean fixture set (at least 12 musical briefs).
- **SC-002**: 0 sends reach a mock transport for a sentence with findings and no Keep choice for that sentence.
- **SC-003**: Keep sends byte-identical text; Sanitise changes only flagged spans (checked byte by byte).
- **SC-004**: 0 planted words appear in any log line or run record of the review.
- **SC-005**: Planting the send check out, or the scan out, makes the named tests fail.

## Assumptions

- The free-text brief is the Proof E sentence (Brief window); the verb panel's free text is out of scope until a later
  id names it.
- Detection is cue-based and lexicon-based, not a statistical model: it catches the common cases and the person sees all
  findings; a missed detail is the existing payload preview's to show (the outbound text is shown before every send).
- Placeholders replace the words; they never add other text.
- Tests use made-up details and scripted mock transports only; no real person, model, key or network.
