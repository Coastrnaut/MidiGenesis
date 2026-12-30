# Feature Specification: A brief that the person cleaned is clean in every text of the writer request

**Feature Branch**: `feat/mg-5360-clean-brief-intent`

**Created**: 2026-12-29

**Status**: Draft

**Input**: The order of the lead session of 2026-12-29: after "Sanitise" in Write only the sentence of the brief is cleaned. The brief's
intent was filled from the first 300 bytes of the original sentence, so the writer request still carries the details. Clean the intent and
every other free text of the brief with its own scan. The question looks at all of them.

## Background

MG-3450 shows personal details (names, health, places, contact details) before a brief is sent and offers Keep, Sanitise, Edit and
Cancel. It looks at the sentence only. The writer request also holds the approved brief, and that brief has more free texts: the intent,
the section names, the tuning, the feel and the role of each lane. A brief read on the computer copies the start of the sentence into the
intent. So a person who chose Sanitise still sends the name and the illness, inside the intent. The request is shown before the send, but
the program has just said that the words are replaced. An AI brief can also repeat a detail in any of these texts, and a person can type
one into a section name; today nobody is asked about those.

What MG-3450 finds in the sentence, its question and its four choices stay. This feature adds the other texts of the brief at Write, and Sanitise, also at the AI
brief step, replaces the found words wherever they are repeated (ruling 549). `amendments/001.md` of MG-3450 names both.

## Clarifications

### Session 2026-12-29

Autonomous run: each answer is the recommended default, a reversible lead decision.

- Q: The person kept the sentence for the AI brief and then presses Write. Is there a second question because the intent repeats words of the
  sentence? → A: No. Words that the person kept in the sentence are kept in the brief's other texts too. A detail that isn't in the sentence
  is asked about.
- Q: A name in the AI's intent has no cue beside it ("Song for Maren"), so its own scan can't see it. Does it stay after Sanitise? → A: No. The
  words that were found in any text of the brief are also replaced wherever else they stand as whole words in the brief, the sentence included. Of a name with
  two words each word is replaced too ("Maren Holloway" found, "Maren" replaced).
- Q: Which texts are free? → A: The sentence, intent, tuning, feel, section names and lane roles, and the name of the earlier brief when it isn't a
  checksum. Everything else is a number or must be one of the profile's own words before Write goes on.
- Q: What does Edit say when the details stand only in the brief, not in the sentence? → A: W1 when all of them are in section names, which can be edited in
  the window; W2 for the texts that can't. The owner reads W1 and W2 on the word list before release.
- Q: Does Sanitise at the AI brief step also replace a repeat without a cue word ("my sister Maren, Maren loves horns")? → A: Yes, by the same rule (ruling 549).
  Otherwise the name leaves in the AI brief's request, and Write finds no cue any more.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Sanitise cleans the whole request (Priority: P1)

A person writes a sentence with a name and an illness, presses Brief, then Write, and chooses Sanitise. The request that is shown and sent
holds none of the flagged words, in no part of it.

**Why this priority**: the program promises that the words are replaced, and today they leave the computer.

**Independent Test**: planted made-up details, a recording stand-in instead of an AI: read the brief, Write, Sanitise; search the shown text and
the sent text for the planted words.

**Acceptance Scenarios**:

1. **Given** a brief read here from a sentence with a planted name and illness, **When** the person chooses Write and Sanitise, **Then** the shown
   request and the sent request hold none of the planted words, and the intent is made from the cleaned sentence.
2. **Given** a sentence whose detail lies across the place where the intent is cut off, **When** the person chooses Sanitise, **Then** no part of the
   detail is left in the intent.
3. **Given** an AI brief whose intent names the person without a cue word, **When** the person chooses Sanitise, **Then** that name is replaced too.
4. **Given** Sanitise was chosen, **When** the brief is shown again, **Then** its texts are the cleaned ones, and Write again asks nothing.
5. **Given** a sentence that names a person with a cue word and once more without one, **When** the person chooses Sanitise at the AI brief step and later
   Write, **Then** neither the AI brief's request nor the writer request holds the name, and there was one question.

---

### User Story 2 - The question looks at every free text (Priority: P1)

A detail that stands only in a section name, the intent, the tuning, the feel or a lane's role is shown in the same question before Write.

**Why this priority**: without it such a detail leaves with no question at all.

**Independent Test**: a clean sentence and one planted detail in one of these texts at a time: the question comes once and names the words.

**Acceptance Scenarios**:

1. **Given** a clean sentence and a planted detail in one other free text, **When** the person presses Write, **Then** the question names the
   words, and nothing is prepared before the answer.
2. **Given** that question, **When** the person chooses Sanitise, **Then** only the flagged words are replaced; every other byte of the
   brief stays.
3. **Given** that question, **When** the person chooses Keep, **Then** the request is sent as written, and the same brief isn't asked about again in this run.
4. **Given** that question, **When** the person chooses Edit, **Then** nothing is prepared and no text changes. When all details are in section names, the
   message is W1 and the focus is on them; otherwise it is W2 and the focus is on the sentence.
5. **Given** the person kept the sentence for the AI brief, **When** Write is pressed and the brief's other texts repeat only those words,
   **Then** no second question comes.
6. **Given** that question, **When** the person chooses Cancel or closes it, **Then** nothing is prepared or sent and no text changes.
7. **Given** any of the four answers, **When** the message is shown or the send is recorded, **Then** it holds the count and the kinds, never the words.

---

### User Story 3 - The send refuses what nobody reviewed (Priority: P2)

A prepared writer request with a detail in any of these texts and no Keep for it is refused before anything is sent.

**Why this priority**: it guards against a caller that forgets to ask.

**Independent Test**: prepare a write for such a brief without a Keep and send it to a counting stand-in: refused, 0 calls.

**Acceptance Scenarios**:

1. **Given** a detail only in a section name and no Keep, **When** the write is sent, **Then** it is refused with `brief.personal_unreviewed` and 0 calls.
2. **Given** a Keep for the sentence only, and a detail in the intent that isn't in the sentence, **When** the write is sent, **Then** it is refused.

### Edge Cases

- A brief without details: no question, and the request and its records are byte for byte as before.
- The same words stand in several texts: the question names them once; Sanitise replaces them everywhere.
- The replacement makes the intent longer than the 400 characters it may have: it is cut to 400 characters, at a whole character.
- The person wrote the intent into the AI's brief as said, or an AI wrote it: it isn't made again from the sentence, only cleaned.
- An earlier brief is named by its checksum, which can look like a phone number: a checksum is never flagged.
- Offline Write sends nothing and asks nothing, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: At Write with an AI, the personal-details check MUST look at the sentence, the intent, the tuning, the feel, every section name, every lane
  role, and the name of the earlier brief when it isn't a checksum. Each text gets its own check.
- **FR-002**: Sanitise MUST also replace words found in one of these texts wherever else they stand as whole words, with the same letters and the same capitals, in any of these texts;
  of a name with two words also each word of three or more letters. What the check finds in the sentence, and how it is counted, stays as in MG-3450.
- **FR-003**: The question MUST name each found detail once, in the form and with the four choices of MG-3450. Its words don't change.
- **FR-004**: Sanitise MUST replace every found detail, and the repeats of FR-002, in every one of these texts and leave every other byte of them as it was. An intent that was copied from
  the sentence MUST be made again from the cleaned sentence. The brief in the window MUST hold the cleaned texts: a section name and a
  lane's role are seen in its fields, the intent, tuning and feel only in the shown request. At the AI brief step Sanitise MUST clean the sentence by the same rule.
- **FR-005**: The shown request and the sent request MUST be the same text, and after Sanitise neither may hold a found detail.
- **FR-006**: A Keep MUST cover exactly the texts that were reviewed. A Keep of the sentence covers the brief's other texts only as far as they repeat details of
  the sentence, or words inside such a detail, whatever they mean there. After a change that adds a detail the question comes again.
- **FR-007**: A write with a found detail that no Keep covers MUST be refused with `brief.personal_unreviewed` before anything is sent.
- **FR-008**: Edit and Cancel MUST prepare and send nothing and change no text. When no detail stands in the sentence, Edit MUST say W1 if
  all details are in section names, with the focus there, and else W2, with the focus on the sentence.
- **FR-009**: Status lines and records MUST hold counts and kinds only, never the words.
- **FR-010**: A brief without a found detail MUST give the same question-free way, request and records as before, byte for byte.
- **FR-011**: No message may be resent, no other AI chosen and no money booked because of this check.

**W1** (new, for the owner's list): "Nothing was sent. The details are in the section names, not in your sentence. Change them there, then press Write again
(*count and kinds; edit*)."

**W2** (new, for the owner's list): "Nothing was sent. The details are in a text of the brief that can't be changed here, not in your sentence. Press Write
again and choose Sanitise, or press Brief for a new brief from your sentence (*count and kinds; edit*)."

### Key Entities

- **Free text of a brief**: a text of the brief that a person or an AI may word freely and that goes into the writer request.
- **Review of a brief**: the details found in all free texts, each once, and a checksum that a Keep is bound to.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With planted details, 0 of the planted words stand in the shown and in the sent request after Sanitise, for a brief read here and for an AI brief, whose own
  request is searched too. Three limits: a repeat with other capitals, a part of a name with one or two letters, and a part of a place or of a contact
  detail ("New York" found, "York" alone stays).
- **SC-002**: For each of the 7 kinds of free text of FR-001 a planted detail brings exactly 1 question, and 0 calls happen before the answer.
- **SC-003**: A kept sentence followed by Write brings 1 question in total, as today.
- **SC-004**: All clean briefs of the test set bring 0 questions, and the request of a clean brief is unchanged byte for byte.
- **SC-005**: Without a Keep, 0 calls reach the AI for a detail in any of these texts.

## Assumptions

- The check knows common cues only and can miss a detail; the request is still shown before the send (MG-3450).
- The AI brief request holds only the sentence. Its question stays as it is; its Sanitise also takes the repeats (FR-004).
- Songs and briefs already stored are not changed.

## Out of Scope

- What counts as a detail (MG-3450, MG-5049), the texts of other AI windows, and the command line, which has no brief send.
