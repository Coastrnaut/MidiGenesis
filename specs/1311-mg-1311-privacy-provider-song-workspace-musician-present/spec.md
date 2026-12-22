# Feature Specification: Show what an offline continuation kept and what an erase left behind (MG-1311)

**Feature Branch**: `feat/spec-ahead-7` (spec-ahead; no new branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: CAP-0025.
- AC-1: "mark retained new part offline continuation: retained and new parts marked". Test
  `backlog.cap_0025.ac01_mark_retained_new_part_offline_conti`. Planted fault: the take history skips the marking step.
- AC-2: "show draft holding erased prompt: drafts still holding prompt listed". Test
  `backlog.cap_0025.ac02_show_draft_holding_erased_prompt`. Planted fault: the history screen skips the listing step.
- Ledger note: "Corrected AC text pending; full review: split".

## Clarifications

### Session 2026-12-22

- Q: Where is the list of drafts kept, so the history screen can show it after reopening? → A: In one new append-only record written in the same change as the erase. It names the entry and the drafts (id, time, reason) and holds no words. The history table and its schema are unchanged.
- Q: What counts as a draft "holding" the words? → A: A saved draft whose stored text contains the request's description as an exact byte match. The description is the field MG-450 search matches first. It is checked across every saved draft of the song, on every branch.
- Q: Which label does a kept part show? → A: The recorded provider profile's label when that profile is still registered, otherwise its recorded id, with "(mock)" added when the part was made by a mock. The recorded model name is shown after it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After "Continue offline", the musician sees which parts the model made and which are new (Priority: P1)

A musician's song session was using a model, the model failed partway, and the musician chose "Continue offline"
(MG-462). Some parts of the work (the candidates a task produced) were already made by the model before the switch. The
offline continuation then makes more. Today the work list shows them all alike, so the musician cannot tell which parts
were kept from the model and which the built-in algorithms made afterwards. Each part of a task that was continued
offline must be marked as either "kept from <provider label>" or "new (offline)".

**Why this priority**: the musician judges and approves these parts, and their origin matters for what they accept and
for how they read later evidence.

**Independent Test**: a song session with one task assigned to a provider. One candidate was made by that provider, then
the task was continued offline, then one candidate was made offline. Reading the work shows the first marked "kept"
with the provider's label and the second marked "new (offline)". A task that was never continued offline shows no marks.

**Acceptance Scenarios**:

1. **Given** a task continued offline with one earlier provider candidate and one later offline candidate, **When** its
   parts are listed, **Then** the first is marked kept with the provider label and the second new.
2. **Given** a task that was always offline, or never switched, **When** its parts are listed, **Then** no mark is shown.
3. **Given** a part whose stored origin cannot be read, **When** it is listed, **Then** it is marked "origin unknown",
   never guessed.
4. **Given** the marking step is skipped (planted fault), **Then** the test fails.

---

### User Story 2 - After deleting a request's words, the musician sees which saved drafts still hold them (Priority: P1)

A musician deletes a request's words from the prompt history (MG-450). The erase notice says earlier copies may remain in
saved drafts (MG-1310 proves exactly that). But the musician cannot see which drafts those are. When the words are
deleted, the song lists the saved drafts that still hold them, by time and reason, and the history entry keeps that list
so the history screen can show it later.

**Why this priority**: it turns the general warning "copies may remain" into a list the musician can act on.

**Independent Test**: plan a brief (one draft is saved), save one more draft holding the same words, and save one draft
without them. Then delete the request's words. The delete result and the history entry both list exactly the 2 drafts
that hold the words. The list holds checkpoint times and reasons, never the words.

**Acceptance Scenarios**:

1. **Given** 2 of 3 saved drafts hold the words, **When** the words are deleted, **Then** exactly those 2 drafts are
   listed (time and reason), newest first.
2. **Given** no draft holds the words, **When** they are deleted, **Then** the list is empty and the notice says no saved
   draft holds them.
3. **Given** the song is reopened, **When** the history screen shows the deleted entry, **Then** the same list is shown.
4. **Given** the listing step is skipped (planted fault), **Then** the test fails.

### Edge Cases

- The words are gone after the delete, so the drafts can only be found at the moment of the delete. The list is built
  then and stored without the words.
- A draft deleted later (if that is ever possible) still appears in the stored list, marked "no longer stored" when
  the history screen cannot find it.
- A request with an empty description: nothing is scanned and the list is empty, never "every draft".
- Old songs whose entries were deleted before this feature show no list and the existing notice. Nothing is
  recomputed and nothing is guessed.
- Parts made by a mock provider are marked kept with the mock's label, never as a real model.
- A task switched offline and later back to a provider: each part is still marked by its own recorded origin (provider
  parts "kept" with their label, offline parts "new (offline)"), so the marks show where a part came from, not its order.
- The marks and the list are read-only views. They change no music, version, decision or budget.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): For a task whose assignment history contains a "continue offline" change, every candidate of that
  task MUST be marked "kept" (with the provider label of Clarifications Q3) when its recorded origin is a provider other than
  offline, and "new (offline)" when its recorded origin is offline.
- **FR-002**: Tasks without such a change MUST show no mark. A candidate whose origin cannot be read MUST be marked
  "origin unknown".
- **FR-003** (AC-2): Deleting a request's words MUST first find every saved draft of the song that holds them, then
  erase the words, and return the list of those drafts (checkpoint id, time, reason) and store it in one append-only
  record in the same change as the erase, without the words. A draft holds the words when its text contains the
  request's description byte for byte, either as typed or as written in the saved draft (escaped the way the draft
  stores text); every saved draft of the song is checked, on every branch. An empty description scans nothing and
  gives an empty list.
- **FR-004**: The history screen MUST show that stored list for a deleted entry, also after reopening. Entries deleted
  before this feature show no list.
- **FR-005**: Stored songs replay unchanged. Entries and candidates stored before this feature give the old views.
  Nothing new is required of old data.
- **FR-006**: No provider calls or spend, and no fallback or provider switch is made by these views. Mocks are labelled
  as mocks.
- **FR-007** (GUI splits): showing the marks in the studio's take or work list, and the list in the history panel, are
  studio-window parts (MG-1311c, MG-1311d).

### Key Entities

- **Part**: a candidate of a task, with its recorded origin (provider profile and model, mock or not).
- **Continue-offline change**: an assignment change of a task to the offline profile, recorded by MG-462.
- **Draft holding list**: checkpoint id, time and reason of each saved draft holding the deleted words.

## Success Criteria *(mandatory)*

- **SC-001**: In the AC-1 scenario, 1 of 1 earlier part is marked kept and 1 of 1 later part new. In the never-switched
  case, 0 marks.
- **SC-002**: In the AC-2 scenario, the list names exactly 2 of the 3 drafts, the same after reopening, and contains 0
  bytes of the deleted words.
- **SC-003**: Each of the four planted faults makes its test fail: marking skipped, marks by order, listing skipped,
  and words in the record.

## Assumptions

- The two acceptance criteria are independent and are proposed as splits:
  - MG-1311a: AC-1 core view.
  - MG-1311b: AC-2 delete list.
  - MG-1311c and MG-1311d: their studio displays.
- The ledger's corrected AC text is pending. FR-001..004 are proposed as that text and need confirming.
- No metric registry rows.
