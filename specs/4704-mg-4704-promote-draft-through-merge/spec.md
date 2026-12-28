# Feature Specification: Promote draft merges through the one merge commit, and a reopened session names who made each change

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4704, spec folder `specs/4704-mg-4704-promote-draft-through-merge`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4704 (reserve; LOST WORK HIGH, audit d451-072 of MG-834). Allocation note:
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, 23:29 entry.

## Background

Promote draft (Run controls) puts the draft of an AI session into main:

- It had a way of its own to store the result, beside the one that Edit > Merge from branch uses. So it stored places that break a musical rule
  without a word, and it didn't note what the merge had settled.
- When a part of the draft was left out, for example a note that is locked in main, the draft counted as merged all the same. The person only
  read how many changes were taken, never what was left out.

A reopened session named the wrong maker:

- The saved session kept no maker for its proposals. After a reopen, every change was announced as made by the session's AI provider,
  also a change that the offline engines had made, and the other way round.

The code facts behind this are in research.md, "Code facts at 3fc1a5524d".

## Clarifications

### Session 2026-12-24

Autonomous run: each question is answered with a documented default (lead decision, reversible).

- Q: How does Promote draft answer semantic findings, given the button has no accept step? → A: It refuses with
  `ws.merge.semantic` (the commitMerge text, listing the findings), stores nothing, and the studio says to review them with
  Edit > Merge from branch, where they can be accepted. Promote never accepts findings by itself.
- Q (2026-12-28, area run): Edit > Merge from branch has no accept step in the studio (only the command line has one), and
  drafts from the generators often have findings, so with the answer above such a draft could never reach main. What
  then? → A: Promote draft gets the accept step itself (FR-011): it lists the places in plain words and asks, with No as
  the default answer. This replaces the pointer to Edit > Merge from branch. That dialog's own missing accept step is
  MG-5288.
- Q: How is the promotion still recorded as a promotion (decision kind Promote, the person's rationale) when
  `commitMerge` records a merge decision? → A: `commitMerge` takes an optional promotion (rationale) and then records
  decision kind Promote with it, as `promoteDraft` does today; every other caller is unchanged.
- Q: What does a fast-forward promotion commit? → A: Exactly the draft's song, as today (MG-834: "a main that has not moved
  since the merge base takes the draft exactly"), now through `commitMerge`.
- Q: When parts of the draft are left out (locked on main, or outside scope), is the promotion refused or stored as
  partial? → A: Stored as a partial merge (one parent, the settled items remembered), as Edit > Merge from branch does, and
  the studio line names what was left out and why. The draft therefore stays mergeable for the rest.
- Q: What does a reopened session say for a proposal saved before this change (no author)? → A: It keeps today's label
  from the session's provider mode. Only records written after this change carry the author. Open decision for the
  owner: show "author not recorded" instead (new text).
- Q: Does the autonomous mode's promote get the same change? → A: Yes; both modes call the one `promoteDraft`, so both
  change together, and `core.autonomous_mode` runs as the second regression.
- Q: Where is the author written into the saved record and with which field name? → A: As an optional object `author`
  (`kind` offline_engine|provider|person, `provider`, `model`, `mock`) on each proposal, filled from the coordinator
  proposal when the record is built (`composer_session.cpp:1090-1110`); bounded like the other text fields (64 bytes
  for kind, 128 for provider and model). The saved provider and model are the ones the live announcement uses (the
  proposal's own, else the exchange's profile and model, `composer_session.cpp:878-882`), so the live and the reopened
  approval give the same label (outside review 2026-12-25).
- Q: A partial promotion has one parent, so the service's MG-2011 check (which runs per merge parent,
  `src/workspace/service.cpp:681-684`) would not see the draft. Is a rejected draft still refused? → A (lead decision
  2026-12-25, reversible): Yes. Every promotion, partial or not, runs the MG-2011 rejected-candidate refusal on the
  draft head in the same save as the commit (`ws.promote.rejected`, unchanged text): the change request names the draft
  head it promotes from even when it is not a parent, and the service refuses it there. Nothing is stored.
- Q: Does the version committed by a restored approval also record the recorded author as its provider? → A: No change
  there in this id: the stored candidate is committed exactly with its own recorded authorship. Only the announcement
  and the decision text use the saved author.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Promote draft never hides what it did not take (Priority: P1)

A person promotes a collaborative or autonomous session's draft into main. When main has moved and some draft changes
are not taken (a note locked on main, an item outside the merge), the promotion is stored as a partial merge, the studio
names what was left out, and the draft is not marked as fully merged.

**Why this priority**: a draft change silently dropped while the draft reads as merged is lost work.

**Independent Test**: a core check that promotes a draft whose change touches a note locked on main: the result has one
parent, the left-out note is named in the summary, and a second merge of the same draft still offers it after unlocking.

**Acceptance Scenarios**:

1. **Given** main moved since the draft started and the draft changes a note that is locked on main, **When** the person
   promotes, **Then** main gets one new version with one parent, the locked note unchanged, and the promotion summary
   lists the left-out note.
2. **Given** the same state, **When** the person later unlocks the note and merges the draft again, **Then** the merge
   offers the note change that was left out.
3. **Given** main has not moved since the draft started, **When** the person promotes, **Then** main's new version equals
   the draft exactly (fast-forward) and has the draft as its second parent, as today.

---

### User Story 2 - Promote draft holds on semantic findings (Priority: P1)

When the merged result has semantic findings (parallel fifths or octaves, a register collision, a drop in chord fit),
Promote draft stores nothing and shows them; the person takes the draft anyway or keeps main as it is (FR-011).

**Why this priority**: the other merge door already holds; promote skipping the hold lets a semantic change in unseen.

**Independent Test**: promote a draft whose three-way merge yields a semantic finding → `ws.merge.semantic`, main
unchanged.

**Acceptance Scenarios**:

1. **Given** a draft whose merge into main has one semantic finding, **When** the person promotes and answers No to the
   question that names it (owner wording), **Then** nothing is stored and the bar says that main is unchanged.
2. **Given** the same draft, **When** the person answers Yes, **Then** it is stored as a promotion, and the version records
   that the findings were accepted.

---

### User Story 3 - A reopened session names who made each change (Priority: P2)

A person reopens a song whose composer session was saved with staged changes from different makers (offline engines,
a provider). Approving one announces the maker recorded for that change, not the session's provider.

**Why this priority**: crediting the wrong maker misreports provenance (constitution VII).

**Independent Test**: save a session with one offline-engine proposal under a provider session, reopen, approve → the
announcement says "offline engines".

**Acceptance Scenarios**:

1. **Given** a saved session run with a provider whose staged proposal came from the offline engines, **When** the person
   reopens the song and approves it, **Then** the announcement names the offline engines.
2. **Given** a saved proposal from the provider with model M, **When** it is approved after reopen, **Then** the
   announcement names the provider and M.
3. **Given** a session record saved before this change (no author), **When** a proposal is approved after reopen,
   **Then** the announcement is as today.

### Edge Cases

- Conflicts between draft and main that are not about locks: refused `ws.merge.conflicts` as today (message
  unchanged). A conflict over material locked on main is settled by keeping main's material; the part is left out and
  named (FR-002).
- A conflict and musical findings together: the conflict comes first, nothing is stored and no question is asked. The person settles the conflict
  with Edit > Merge from branch. That dialog can't accept findings yet (MG-5288), so if the settled merge still has findings, it is held there and
  main stays as it is. The way on until MG-5288: change the draft or main so that the conflict is gone, then promote again.
- A draft whose candidate was rejected: refused `ws.promote.rejected` (MG-2011, inside the service, same save) for a
  fast-forward, a full merge and a partial (one-parent) promotion alike (FR-008).
- The person edited main meanwhile without saving: refused `ws.edits.unsaved` before staging, as today.
- A saved record with an author field of the wrong type: the record is refused `ws.session.field` like any malformed field.
- The author is stored as labels only (kind, provider name, model label, mock flag): no prompt, reply or key.

## Requirements *(mandatory)*

### Functional Requirements

Words used below: a *partial merge* is a merge that left parts of the draft out. Its version names only main as the version it came from
("one parent"), so the draft still counts as not fully merged. A full merge names main and the draft ("two parents").

- **FR-001**: Promote draft MUST store its result in the same way as Edit > Merge from branch. When parts of the draft are left out, main gets a
  partial merge, and what was settled is remembered. Given main moved and the draft changes a note locked on main,
  When the person promotes, Then the new version has one parent and the note is unchanged. Planted-fault test: naming
  the draft as second parent all the same turns the partial-merge case of `core.collaborative_mode` red.
- **FR-002**: The promotion summary and the studio success line MUST name the parts left out (locked notes and other
  left-out items) with their reason (owner wording for the new line). Notes are named by track and bar, once for all notes with the same
  reason: "track 10 (Bass) bar 3, 1 change (locked)", as Edit > Merge from branch names them. Given FR-001's case, When the promotion ends, Then
  the line names the left-out note. Tests: `core.collaborative_mode` (the summary) and
  `TestJourneyFollowups::promoteNamesWhatIsLeftOut` (the line in the window). Planted-fault test: dropping the left-out list from the summary
  turns both red.
- **FR-003**: Promote draft MUST NOT store places that break a musical rule (findings: parallel fifths or octaves, two parts in each other's register, a
  worse chord fit) unless the person said yes to them (FR-011). Without the yes it is refused with `ws.merge.semantic` and nothing is stored. Given a draft whose
  merge has a semantic finding, When the person promotes, Then it is refused and main's head is unchanged. Planted-fault
  test: accepting the findings without the person's yes turns the semantic case red.
- **FR-004**: The stored promotion MUST still be recorded as a promotion ("Promote") with the person's reason. When main has not changed since
  the draft began, main's new version MUST equal the draft exactly and name the draft as its second parent. Given main unmoved, When the person
  promotes, Then main's content hash equals the draft's and the decision is Promote. Planted-fault test: recording a
  Merge decision turns a new decision-kind case in `core.collaborative_mode` red (that check has no decision case today).
- **FR-005**: A promotion MUST be remembered like any merge, so a later merge of the same draft offers only
  what is left. Given FR-001's promotion and the note unlocked, When the draft is merged again, Then only the left-out
  change is offered. Planted-fault test: skipping the remembered merge turns this case red (all items offered again).
- **FR-006**: The saved composer session record MUST keep each proposal's author (kind, provider, model label, mock), and
  a reopened session MUST announce that author on approval. Given a saved offline-engine proposal in a provider session,
  When it is approved after reopen, Then the announcement names the offline engines. Planted-fault test: announcing from
  the session's provider mode again turns a new reopen case in `test_mg4147_approval_draft` (the existing
  "from the saved session" test, `tests/gui/test_mg4147_approval_draft.cpp`) red.
- **FR-007**: A record without the author MUST still load and announce as today. Given a record saved before this change,
  When it is reopened and approved, Then it loads and the announcement uses the session's provider mode. Planted-fault
  test: requiring the field turns the old-record case of `core.mg4207_session_record_standalone` red.

- **FR-008**: A partial (one-parent) promotion MUST still run the MG-2011 rejected-candidate refusal on the draft head,
  in the same save as the commit. Given main moved, a note locked on main and the draft's candidate rejected, When the
  person promotes, Then it is refused `ws.promote.rejected` and main's head is unchanged. Planted-fault test: running the
  refusal only on merge parents again (today's `service.cpp:681-684`) turns the partial-rejected case of
  `core.collaborative_mode` red.

- **FR-009** (judge 2026-12-26): The promoted version and the session's promotion record MUST be stored in one step, so
  a failure stores neither and promoting again works once. Given a planted failure of that one write, When the person
  promotes, Then main and the session record are unchanged; promoting again stores one version and one record.
  Planted-fault test: writing the record in a second step again turns `checkPromotionRecordedWithTheVersion` red.
- **FR-010** (judge 2026-12-26): A proposal author longer than the saved record accepts MUST be cut when it is written
  (kind 64 bytes, provider and model 128 bytes, at a whole character), never make the saved session unreadable. Given a
  model name of more than 128 bytes, When the session is saved and read back, Then it loads with the name cut.
  Test: `core.mg4207_session_record_standalone` (a model name of 130 bytes). Planted-fault test: writing the full name again turns it red
  (the record refuses with `ws.session.field`).
- **FR-011** (area run 2026-12-28): When musical findings hold a promotion, Promote draft MUST name every place in plain
  words (the first 12, then how many more) and ask the person, with No as the default. The question also says what stays
  unchecked: nothing checks how the places sound, and a later promotion doesn't name them again. Only a yes stores the
  draft, and it covers exactly the findings shown in exactly that version of the draft: when either differs, the draft is
  held again. The version records how many findings were accepted. Given a draft with parallel fifths, When the person says
  No, Then main is unchanged; When the person says Yes, Then main has the draft. Planted-fault test: promoting without
  asking turns `promoteAsksAboutMusicalFindings` red; accepting a finding that was not shown, or another version of the
  draft, turns `core.collaborative_mode` red.

### Key Entities

- **Promotion summary**: fast-forward or not, count taken, left-out parts with reasons, base revision.
- **Saved proposal record**: id, role, summary, status, base, candidate, and now its author (kind, provider, model, mock).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested promotions where draft parts are left out, the result is a one-parent version and every
  left-out part is named to the person.
- **SC-002**: Promote draft and Edit > Merge from branch give the same stored content for the same draft and main in
  100% of tested cases (apart from the decision kind). Test: `core.collaborative_mode`, checkSameAsMergeFromBranch (same content hash).
- **SC-003**: Every proposal approved after a reopen is announced with the maker recorded when it was staged (100% of
  tested records written after the change).

## Assumptions

- The session record schema keeps its name; the author is an optional new field, so older programs ignore it and older
  records load (FR-007).
- New person-visible text (the left-out line, the question about musical findings) is owner wording.
- No change to MCP or CLI promotion paths: they already use `runMergeAction`/`commitMerge`. They gain FR-008's
  partial-promotion refusal through the same service check.
- Privacy and sending: no provider call, send or resend is added; the saved author holds labels only; a restored
  approval never contacts a provider (MG-4147 behaviour kept), and no maker is switched silently (the announcement
  names the recorded maker or, for old records, today's label).
- Evidence: the CTest output of the tests named in the FRs (part targeted run and the batch gate's run folder) and the
  planted-fault outcomes in the implementing commit messages.
- Overlaps: MG-834 (promotion), MG-2011 (rejected-candidate refusal), MG-2547 (Promote decision on merges), MG-4263 (Edit
  > Merge from branch through `commitMerge`), MG-4147 (approval of a restored session), MG-4207 (session record).
