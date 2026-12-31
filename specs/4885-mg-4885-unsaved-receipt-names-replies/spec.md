# Feature Specification: After a crash before the receipt, name the kept replies and the cost of a rerun

**Feature Branch**: `feat/mg-1373-recovered-reply` (on top of MG-1373)

**Created**: 2026-12-25

**Status**: Draft. New visible wording waits for the owner; the defaults below are used until then.

**Input**: MG-4885 (money, lost work; Music's item 1 on MG-1373). When the runner ends after it has saved a reply but before it
wrote the reply receipt, the song is uncertain and the only advice is to rerun it. The person is not told that text came and was
kept, nor that a rerun is a new paid send. The answer must name each kept reply file and say that it may be incomplete before it
mentions a rerun, and must say that a rerun is a new paid send. A kept file that a refused receipt does not match must not be offered as
this song's reply.

## Words

- **Receipt**: MG-1373's `reply-receipt.json`, written beside a valid reply before the record is rewritten.
- **Kept reply file**: a reply text that the runner stored in the attempt folder before it ended: `reply.txt` and the per-reply
  files `reply-1.txt`, `reply-2.txt`, ... that it stores for a continued or limited answer.
- **Recovery note**: `recovery.json`, written when a runner takes over a folder whose record still says "sending" (MG-3675, MG-1373).
- **Common sentences**: the owner-pending defaults of MG-4725 ("Visible wording", specs/4725-mg-4725-no-result-is-uncertain on
  spec/uncertain-sends), in their present form (0df7e2e60d: "This answer may be incomplete."). MG-4725 owns these words; when it
  lands or the owner changes them, its words win and this feature's one copy is changed to match.

## Facts at 038b917b2c

- With no receipt, or a receipt that could not be saved (`receipt_unsaved` event), recovery writes the note
  `uncertain / uncertain / factory.runner_gone` with `spend: unknown_at_bound` and the next action "the runner ended before an
  outcome; check the account, then factory rerun --cell N" (src/ai/factory/factory_watch.cpp, recoverSending).
- Before any runner takes the folder, status reads such a cell as "the send has no outcome (interrupted); check the account, then
  factory rerun --cell N" (src/ai/factory/factory_run.cpp, cellStates).
- Neither sentence names a reply file that is on disk, and neither says that a rerun is a new send that can be charged.
- MG-1373 FR-007: "Attempt folders without a receipt ... MUST take today's route unchanged." Its outcome (state, class, code, spend,
  no adoption, no send) stays; MG-1373's spec is not edited.

## Clarifications

### Session 2026-12-25

Writer's defaults, reversible.

- Q: What does this change for folders without a receipt (MG-1373 FR-007)? → A: only the words of the next action and one new list of
  kept files in the recovery note. State, class, code, spend, the event and "nothing adopted, nothing sent" stay as FR-007 says.
- Q: Which files count as kept replies? → A: `reply.txt` and `reply-N.txt` (N = 1, 2, ...) that exist in the attempt folder and can
  be read, in that order (reply.txt first, then by N). Other files (joined.txt, stream.jsonl) are not named: they are not answer
  texts of their own or are named by other features.
- Q: Which sentence when no reply file is kept? → A: the common sentence and the next step with its cost; no "Kept:" sentence and no
  file name.
- Q: Where is it shown? → A: in the recovery note's next action, so `factory status`, status.tsv and the Run page show it as they
  show the note today; and in status before any runner took the folder, which reads the same files.
- Q: Does the next action of a refused receipt also give the refusal reason in words? → A: no. The reason stays in the note's
  `receipt_refused` field (MG-1373 FR-004). But the kept file is not offered as this song's reply: the kept sentence is the
  unmatched one ("Kept: reply.txt. It could not be matched to this request, so it is not used."), the same for every reason
  (outside judge, 2026-12-25: a reply of another run, song or request, or changed bytes, must not read as this song's).
- Q: Is the whole answer perhaps there? → A: yes, the main case is a stop after the whole reply was saved and before its receipt, so
  the words say "may be incomplete", never "is incomplete" (MG-4725 0df7e2e60d; outside judge, 2026-12-25).
- Q: Does status before any runner check the receipt? → A: yes, with the same check as the recovery, so status and the later note
  give the same sentence.
- Q: Are kept files named with their folder? → A: by file name only; they are always in the attempt folder that the status line names.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Kept replies are named before a rerun (Priority: P1)

A factory run is killed after song 1's reply is saved but before its receipt. When the folder is opened again, the person reads
that the request may have been sent and charged, which reply files were kept and that the answer may be incomplete, and only then that
a rerun is a new paid send.

**Why this priority**: "check the account, then rerun" invites paying twice and hides text that already came.

**Independent Test**: a planted route answers song 1, the receipt write fails and the final record write fails (MG-1373's crash
seams); the folder is opened again; the note and status of song 1 read the common sentence, "Kept: reply.txt. This answer may be
incomplete." and the next step with its cost, in that order; the route counted one send for song 1.

**Acceptance Scenarios**:

1. **Given** song 1's record says "sending", no receipt and `reply-1.txt` and `reply-2.txt` on disk, **When** the folder is opened,
   **Then** the note's next action is the common sentence, then "Kept: reply-1.txt, reply-2.txt. This answer may be incomplete.", then
   "Check your account first, then: factory rerun --cell 1. Sending this song again is a new request and uses allowance again."; the note lists both files; song 1 is uncertain
   with `factory.runner_gone` and `unknown_at_bound`, and is not sent again.
2. **Given** only `reply.txt`, **When** opened, **Then** the kept sentence names `reply.txt` only.
3. **Given** a receipt that could not be saved (`receipt_unsaved` event) after `reply.txt` was saved, **When** opened, **Then** the same
   as scenario 2.
4. **Given** the same folder before any runner took it, **When** status is read, **Then** the next action reads the same three
   sentences.
5. **Given** a receipt on disk that MG-1373 refuses (another run, song, attempt or request, changed bytes, another route, or
   unreadable), **When** the folder is opened or status is read, **Then** the kept sentence is "Kept: reply.txt. It could not be
   matched to this request, so it is not used.", the reason stays in `receipt_refused`, and nothing is adopted or sent.

---

### User Story 2 - No kept text, no file named (Priority: P1)

**Why this priority**: a file name that is not there would send the person looking for a reply that never came.

**Independent Test**: a planted "sending" record with no reply file and no receipt; the next action is the common sentence and the
next step with its cost; no "Kept:" and no file name.

**Acceptance Scenarios**:

1. **Given** a "sending" record with no reply file and no receipt, **When** the folder is opened, **Then** the next action is the
   common sentence and the next step with its cost, with no "Kept:" sentence and an empty list of kept files.

### Edge Cases

- A receipt that checks out: MG-1373 adopts the reply; this feature changes nothing there.
- A refused receipt (any MG-1373 FR-004 reason): the song stays uncertain with its reason in `receipt_refused`; the next action is the
  common sentence, the unmatched kept sentence naming the files, and the next step (FR-007).
- A kept file that cannot be read (removed between the look and the read, no permission) is not named.
- `reply-N.txt` numbers with gaps (reply-1.txt and reply-3.txt): each existing file is named in number order.
- A live runner holds the folder: no note is written (MG-1373 FR-009); status says the live runner is sending it, as today.
- A recovery note written before this feature keeps its old words and has no `kept_files`; notes are written once and never
  rewritten (MG-3675 FR-005). A person sees the new words on the next crash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a recovery note is written without adopting a reply (no receipt, a refused receipt or an unsaved receipt), its next
  action MUST be, in this order: the common sentence; when at least one reply file is kept, the kept sentence naming each kept file;
  then the next step with its cost for this cell.
- **FR-002**: The note MUST list the kept files by name (`kept_files`, empty when none). It MUST name only files that exist in the
  attempt folder and can be read, `reply.txt` first and then `reply-N.txt` in number order.
- **FR-003**: Status of a cell whose record says "sending" with no note and no live runner MUST give the same next action as FR-001,
  from the same files.
- **FR-004**: State, class, code, spend booking, the event and the record file MUST stay as MG-1373 FR-007 leaves them: uncertain,
  `factory.runner_gone`, `unknown_at_bound`, one event, the record never rewritten. Nothing is adopted, sent, resent or retried, and
  no route, provider or key is switched.
- **FR-005**: The words are the MG-4725 defaults (present form) in "Visible wording" below. Each is one string in the product, so the owner's later
  words change it in one place.
- **FR-006**: Tests use planted routes and planted folders only: no program started, no model called, no connection opened.
- **FR-007**: When a receipt is on disk and refused (MG-1373 FR-004), the kept sentence MUST be the unmatched one, so no kept file
  is offered as this song's reply; status before any runner MUST use the same check and give the same words.
- **FR-008**: The note and the words MUST name file names only, never any reply text.

### Key Entities

- **Recovery note** (existing, extended): adds `kept_files` (list of file names) for a reply that was not adopted; the next action
  changes as FR-001.

### Visible wording (WAITING FOR OWNER; defaults from MG-4725)

| Where | Words |
|---|---|
| Common sentence | The request may have been sent, but how it ended is not known. It may have been charged or counted against your plan. It was not sent again. |
| Kept sentence | Kept: reply-1.txt, reply-2.txt. This answer may be incomplete. |
| Kept, unmatched (refused receipt) | Kept: reply.txt. It could not be matched to this request, so it is not used. (new; not in MG-4725) |
| Next step | Check your account first, then: factory rerun --cell N. Sending this song again is a new request and uses allowance again. |

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the crash-before-receipt drill with kept replies, 100% of runs name every kept reply file and call the answer
  possibly incomplete before the rerun advice, with 0 extra sends.
- **SC-002**: In every planted folder without kept text, 0 file names are given.
- **SC-003**: Every rerun advice of a recovered-uncertain song says that it is a new paid send.
- **SC-004**: State, code and spend of every such song are the same as before this feature (0 changed outcomes).

## Traceability

| Requirement | Test (planned) | Plant (must turn it red) |
|---|---|---|
| US1-1..3, FR-001, FR-002, FR-004 | backlog.cap_0087.ac01 (factory_reply_recovery_check, new part) | today's next action restored |
| US1-4, FR-003 | the same check, status before reopening | today's status words restored |
| US2-1, FR-002 | the same check, no kept text | the kept sentence always given |
| FR-007 | the same check, refused receipt (k5) and status before reopening | the plain kept sentence for a refused receipt |

## Assumptions

- MG-4725's defaults are the words until the owner answers; MG-4725 may land later and replace them in one place.
- The Run page and `factory status` show the note's next action as they do today; no new page or control.
- This is a wording and record change on MG-1373's recovery; it needs no new CLI command or MCP tool.

## Dependencies

| Id | Why |
|---|---|
| MG-1373 | the receipt, the recovery note and its crash seams |
| MG-4725 | owns the common sentences (owner-pending); whichever lands second takes the other's present words, and MG-4725's words win |
