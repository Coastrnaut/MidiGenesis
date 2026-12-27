# Feature Specification: Claude Code answers are not kept before Apply

**Feature Branch**: `spec/t1-privacy-b`

**Created**: 2026-12-24

**Status**: Draft (WAITING FOR OWNER: FR-007 consent and window sentences; see "Conflicts with earlier decisions")

**Input**: MG-4607 (T1 privacy; decision 446, dialogue B; research R155 row c137 at fc642405e1; R157 second reader). "Claude Code
answers kept on disk as plain text before Apply while the summary says raw transcripts are not kept. Owner rule: raw AI reply text
is never stored unless transcripts are on." Repairs the Claude Code studio route of MG-3588.

## Words

- **Answer**: the raw text Claude Code sends back for one studio request (AI verbs tab or "New song with AI").
- **Raw stream**: the line-by-line output Claude Code wrote while it answered.
- **Transcripts on**: the open song's encrypted workspace transcripts are switched on (Tools > Transcripts, the song's
  `TranscriptSettings.enabled`, include/midigenesis/workspace/transcripts.h:41-44, MG-491/MG-4207); off is the default. This is the
  setting `keepExchangeTranscript` checks (transcripts.h:133). (Reader T1R, 2026-12-24: the earlier definition named the provider
  studio's `transcriptRetentionDays`, studioprefs.h:36, which governs the separate MG-179 per-session files and not the store FR-003
  writes to; it is not used by this feature.) A new song in the "New song with AI" window has no store before Apply, so its
  transcripts are off until then.
- **Encrypted transcript store**: the store of MG-491: only already-redacted text, only as ciphertext for the person's Windows
  account, with an expiry, deletable without touching music; it has no plain-text path.
- **Musical result**: the song, chart or candidate that the studio checked and made from an answer.
- **Call record**: the line the studio keeps per request in the project's provider audit (names and hashes, no text).

## Facts at the copy's commit (integ/rolling, read 2026-12-24)

- Every complete answer is written as a readable `.txt` file under the data folder (`replies/call-N.txt`) as soon as it arrives,
  before Apply (src/qt/cli_studio_route.cpp:116-135 `keepNewCallFile`, called at :822).
- A send that returned no usable answer also keeps the answer and the raw stream (`.stream.jsonl`) in that folder
  (cli_studio_route.cpp:99-108, MG-4067).
- The summary says "Not kept: raw request transcripts are not stored (opt-in only)." (src/ai/consent/privacy_summary.cpp:88-90),
  and the new-song window says "The new song is kept in memory until you apply the AI's song; nothing is saved before that."
  (src/gui/ai_new_song_window.cpp:44).
- R157: the Claude Code exception appears only on the offline privacy page (privacy_summary.cpp:46); tests/gui/
  test_verb_reply_kept.cpp:962-976 finds the new-song answer file before Apply, so that test pins today's behaviour.

## Conflicts with earlier decisions

The owner rule given for this feature ("raw AI reply text is never stored unless transcripts are on") reverses three earlier
decisions. They are named so the owner can confirm once:

1. MG-3588 FR-016: "the raw reply text MUST be kept in the project, excluded from the portable archive by default".
2. MG-4067: a complete answer left unused by Cancel, and the raw stream of a failed send, are kept so a paid answer is not lost.
3. MG-4398: the owner-approved consent sentence of 2026-12-23: "MidiGenesis stores each answer as readable text in its own data folder
   on this computer; it stays there when you delete the song. ..." That sentence becomes untrue with this feature and must change
   (FR-007).

This spec follows the owner rule. If the owner keeps the earlier decisions instead, the fallback is text only: the summary and the
new-song window say that answers are kept as readable text (FR-008).

## Clarifications

### Session 2026-12-24

Lead decisions, reversible; the shown text waits for the owner's yes.

- Q: With transcripts off, how is a paid answer kept from being lost? → A: The musical result is checked and stored before it is shown
  (Round 3 rule); the answer text stays in memory while its window is open, and closing the window with an unused answer asks first
  (as today for a paid unsaved answer). After a crash the musical result is there; the raw text is not.
- Q: With transcripts on? → A: The answer, redacted, goes into the encrypted transcript store tied to its call record. The raw stream is
  not kept in either case (it holds the same text and more).
- Q: The AI verbs panel names the file that holds a kept answer (keptReplyPlace, src/gui/ai_verb_panel.cpp:384). What does it say now?
  → A: Its existing "the text is only in this window" sentence (ai_verb_panel.h:66), never a file; with transcripts on, that it is kept
  encrypted. No new sentence beyond FR-007.
- Q: What about files already written by earlier versions? → A: They are not deleted by this feature (deleting a person's files is the
  owner's call). The privacy page names the folder so the person can delete them; a later id may offer removal.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No answer text on disk while transcripts are off (Priority: P1)

A person makes a new song with AI through Claude Code and has not switched transcripts on. Today the answer is already in a readable file
before Apply, though the window says nothing is saved. With this feature no file holds the answer text.

**Why this priority**: a stated privacy promise is broken on every Claude Code send (T1).

**Independent Test**: offscreen studio window, stand-in Claude Code program with a known answer; search every file under the data and
project folders for a planted phrase from the answer.

**Acceptance Scenarios**:

1. **Given** transcripts off, **When** the stand-in answers a new-song request and the person has not applied it, **Then** no file under
   the data folder or the project holds the planted phrase.
2. **Given** the same, **When** the person applies the song, **Then** the song is stored (its notes, and a chart if the answer had one), and
   no file holds the words around the chart.
3. **Given** transcripts off and an AI verb on an open song, **When** the answer arrives and is applied or discarded, **Then** no file holds
   the planted phrase.
4. **Given** a send that ended without a usable answer (Cancel after a complete answer, or a failed check), **When** it ends, **Then** neither
   an answer file nor a stream file is written, and the call record holds only names, the answer's hash and how it ended.

### User Story 2 - Transcripts on keeps answers encrypted (Priority: P2)

**Acceptance Scenarios**:

1. **Given** transcripts on, **When** an answer arrives, **Then** it is kept only in the encrypted transcript store, readable only by the
   same Windows account, and no plain file holds it.
2. **Given** transcripts on and the cipher is not available, **When** an answer arrives, **Then** nothing is stored and the window says the
   transcript could not be kept (no plain-text fallback).

### User Story 3 - The texts say what is kept (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the feature is in, **When** the person reads the Claude Code consent, the summary and the new-song window, **Then** each says what
   this feature does (FR-007), and none says answers are stored as readable text.

### Edge Cases

- With transcripts on, an answer over the transcript size limit (1 MiB of text, `kMaxTranscriptPlaintext`,
  include/midigenesis/workspace/transcripts.h:24): not kept, and the window says so; nothing is cut. With transcripts off the limit does
  not apply, as nothing is kept.
- "New song with AI": before Apply there is no song store, so the answer is never kept, whatever another song's setting is.
- A kill after the answer arrived and before the musical result was stored: on restart nothing is resent (no automatic resend) and the
  call record shows the call as answered with no stored result.
- Discarding an answer: the in-memory text is dropped; the call record stays.
- Factory batches started from the command line keep their own transcripts in run folders (CLAUDE.md lane rule); out of scope here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With transcripts off, the studio MUST NOT write the text of a Claude Code answer, in whole or in part, to any file, before or
  after Apply, except as part of the musical result the person applies. "Any file" includes the `replies/` folder, the call record, the
  song's project folder, the studio's logs and a Claude Code stream transcript (the studio route MUST keep giving Claude Code no
  transcript folder; today only the factory route gives one, src/qt/factory_cli_route.cpp:46, and src/qt/claude_cli.cpp:285 writes the
  stream only when one is given). "Part of the musical result" means the notes, and the chart text when the answer had one; the words
  around the chart and any other answer text are not part of it.
- **FR-002**: With transcripts off, the studio MUST NOT write the raw stream of a Claude Code send to any file.
- **FR-003**: With transcripts on, the answer MUST go only into the encrypted transcript store, already redacted, linked to its call record;
  if that store refuses or the cipher is missing, nothing is stored and the person is told.
- **FR-004**: The checked musical result MUST be stored before it is shown (Round 3 rule), so a crash after the answer loses no music.
- **FR-005**: The call record MUST keep names, the answer's hash, its size and how the call ended; never text.
- **FR-006**: No automatic resend on restart or on a missing answer file.
- **FR-007** (shown text; WAITING FOR OWNER): proposed replacement for the MG-4398 consent sentence: "MidiGenesis does not store the answer
  text unless you switch transcripts on; then it keeps it encrypted for your Windows account. The song itself can contain parts of an
  answer, such as the chart, once you apply it." Proposed new-song window sentence: "The new song is kept in memory until you apply the AI's
  song; the answer text is not saved." (Reader T1R, 2026-12-24: "unless transcripts are on" was dropped from this proposal, because a
  new song has no store and no transcripts before Apply; still waiting for the owner.) The owner's yes is recorded in an "Owner
  decisions" section at the end of this spec.md (date, time in EST, the owner's words verbatim, the relaying session, and which of
  FR-007 or FR-008 was chosen) and named in the ledger notes; until then nothing of this feature is built. The summary's "transcripts" statement stays and becomes true.
- **FR-008** (fallback, only if the owner keeps the earlier decisions): the summary and the new-song window say "Claude Code answers are
  kept as readable text in the data folder" and the code is unchanged.
- **FR-009**: tests/gui/test_verb_reply_kept.cpp:962-976 (and the other tests that expect the answer file) MUST change their expectation
  in the same commit, each change named in the commit message. At the copy's commit the studio tests that name the answer or stream
  files are (reader T1R, 2026-12-24, by a search for `replyPath`, `replyFile`, `keptReplyPlace`, `replies/call` and `.stream.jsonl`):
  tests/gui/test_verb_reply_kept.cpp, tests/gui/test_ai_verbs_gui.cpp, tests/gui/test_offline_stops_claude_code.cpp,
  tests/gui/test_proof_e_gui.cpp, tests/qt/test_claude_cli_mg4067_reply_kept.cpp and tests/qt/test_claude_cli_studio_route.cpp. Each is
  checked; one that pins only the factory route (tests/core_standalone/factory_provenance_check.cpp) stays unchanged.
- **FR-010**: The no-file tests (tasks.md T003 for New song with AI and T004 for the AI verbs tab, both in
  tests/gui/test_verb_reply_kept.cpp) search the data and project folders for the planted phrase and measure SC-001; T005
  (tests/gui/test_mg4048_verb_reply_refused.cpp) covers the unused and failed sends and the call record; T011 covers transcripts on. Each
  planted run's CTest log is kept outside the repository (C:/GIT/MidiGenesis-tmp/spec-handover/planted-4607-<plant>.log). (Reader T1R,
  2026-12-24, after research R171/R172: "the one test" was wrong, as both entry points share the answer write.)

### Key Entities

- **Call record**: call number, model, flags, answer hash, size, outcome; no text.
- **Transcript entry** (only when on): ciphertext, expiry, link to the call record.

## Success Criteria *(mandatory)*

- **SC-001**: In each story 1 scenario, 0 files under the data and project folders hold the planted phrase.
- **SC-002**: With transcripts on, the only copy of the phrase is ciphertext in the transcript store (0 plain copies).
- **SC-003**: Each planted fault turns red exactly the tests named for it and no other test:
  - the answer `.txt` written again at cli_studio_route.cpp:821-822: T003 and T004;
  - the failed-send `.txt` or `.stream.jsonl` written again in keepCliReplyAndStream (:99-108): T005;
  - answer text written into the call record: T005;
  - with transcripts on, a plaintext copy written when the cipher is missing (a fallback): T011.
- **SC-004**: After a kill between answer and Apply, the restart shows the stored musical result (when it was stored) and its call record
  as answered, offers no Resend by itself, and the stand-in Claude Code program records 0 new starts.

## Assumptions

- The stand-in Claude Code program of the test suite answers without a `claude` process or network.
- Earlier answer files are left in place (owner's call to delete).
- The API route keeps no answer files today; T-task checks this and names it in the converge table. (Reader T1R, 2026-12-24: the
  `keepNewCallFile` writes are in src/qt/cli_studio_route.cpp only, :104-107 and :821-822; src/ai/api_verb_route.cpp and
  src/gui/api_verb_transport.cpp open no file at the copy's commit; the API route's text goes only to the encrypted, opt-in workspace
  store, src/gui/mainwindow.cpp:321. The task re-checks this at implement.)
- No send rule changes: no automatic resend (FR-006), no switch to the API route or another provider when an answer cannot be kept, and
  the offline path is unchanged.
