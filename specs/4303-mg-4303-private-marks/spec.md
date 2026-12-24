# Feature Specification: Real private marks (MG-4303)

> **The owner said yes on 2026-12-23** (question O1): build private marks for real, so that parts marked private are never sent to an
> AI; at first a song with such a mark can't use AI at all (question O3). **Stage 1** is built now: the marks, and every AI route refuses a
> song with any mark. **Stage 2** (leaving the marked parts out and sending the rest) is not built now.

**Feature Branch**: `spec/mg-4303-private-marks` (specification and build)

**Created**: 2026-12-23

**Status**: Approved by the owner; repaired on 2026-12-23 after a critical reading against the joint branch of that day

**Input**: The public guide promised that tracks and bars which a person marks as private are never sent to an AI. No
window, command or tool can set such a mark, and no AI feature looks at one. Research listed every way song content
leaves the program ("What each AI route really sends" and "What every MCP tool gives", research, 2026-12-23, read at
`c5a5429958`). This feature makes the promise true: a person can set the mark, the song keeps it, and every AI way obeys
it.

## Words used here

- **Mark**: the person's statement "no AI may see this part".
- **Marked part**: all music and text that a mark covers.
- **AI**: any language model that MidiGenesis sends text to, on the internet, on another computer of your network (an approved
  server) or on this computer, and any assistant
  program that is connected to MidiGenesis over MCP.
- **Route**: one way by which song content can reach an AI. The routes are numbered R1 to R12 as in research's list.
- **Cleaned copy**: a copy of the song from which every marked part has been taken out. It exists only in memory.
- **Leave out**: the route works on the cleaned copy, and the person is told so before the send.
- **Refuse**: nothing is sent, nothing is counted as cost, and the person is told why.

## Clarifications

### Session 2026-12-23

- Q: Does "New song with AI", "Compose with AI" or *Generate > Compose* work while the open song has a mark? → A: Two cases. Started from inside the marked song, whose brief would be stored there: refused in stage 1 (tests
  `private.route.r3_create`, `r4_compose`, `r5_generate`). The window for a NEW song, with a marked song merely open: not refused, and it sends
  only what is typed there (no test yet).
- Q: Does a mark stop a request that already runs? → A: No. The next request, the next retry and the next repair are refused. Claude Code can continue by itself inside a request that has started.
- Q: May a person take over a candidate that changes a marked part? → A: Not when it comes from an AI, a role or an assistant; it is refused like the answer itself.

No person was asked. Each answer is the most careful one for privacy that the sources allow; the owner's own questions are in
the list below.

- Q: Requests and MCP answers hold fingerprints and version tokens that are calculated from the full song. May they go out for a song with marks? → A: No. A fingerprint of the full song lets someone test a guess and shows when a private part changed. Fingerprints that go out are those of the cleaned copy; an assistant gets a neutral version handle that the program translates back.
- Q: The chord line belongs to the song, not to a track. What happens to it when only a track is marked? → A: Chord symbols are left out wherever a marked track sounds, guessed or entered, because they can describe exactly that part.
- Q: What does an assistant or role learn when it tries to change a marked place? → A: One fixed sentence without name or place, the same each time. The person sees the attempt and the place in the local record.
- Q: From when does a mark count? → A: From the moment it is set. In a song workspace it is stored at once, and another program with the same song open uses it from its next send on. In a plain song file it counts at once in the open program and is in the file after the next save; the program says so, because it never writes the person's file without a save.
- Q: What does the owner's yes of 2026-12-23 cover? → A: O1 (build it) and O3 (first every AI feature refuses a song with a mark). O2 and O4 to O8 had no answer of their own; the recommended answers count until the owner says otherwise. In stage 1 only O2, O5 and O8 have an effect.
- Q: From where does the check before a send know the present marks? → A: From the request. Each request names the song it was made from, and the marks of exactly that song are read at the send. If only the connection knew the song, a request written from song A could go out after the person opened song B.
- Q: A draft that an AI role or assistant made waits for the person's decision. Does setting a mark change that draft? → A: No. A new version would make the draft look like the person's own and break its approval. The mark holds for it all the same, because the marks of all branches count together, and it is written into the draft at the moment the draft is taken over, promoted or saved elsewhere.
- Q: An older version without the mark becomes a new branch, or is written to a file of its own. Is it protected there? → A: Yes. The present marks are written into the new branch and into the file.
- Q: An assistant runs the command line for the person. May it remove a mark? → A: No. Where the program can tell that an assistant's session runs the command, removing is refused, also with the confirming word. Setting a mark is allowed, because it only protects more.
- Q: Does a refusal come before the question for consent and before the cost record? → A: Yes. Each route asks for the marks first; the common check at the send is the second line and also catches a mark set in between.
- Q: Does the rule hold for stand-in and recorded models on the command line, which send nothing? → A: Yes, for commands that would hand them song content. One rule is easier to trust and to test.
- Q: How does a person settle marks that can't be read, or a mark that lost its place? → A: The program replaces them by one mark on the whole song when the person says so. That is a normal mark: the song stays private, and the person can set new marks and then remove it with the usual question. Nothing is opened by settling.
- Q: What happens to a mark on several tracks when the person deletes one of them? → A: The mark stays on the other tracks. It goes only with its last track, and undo brings it back.
- Q: May a refusal because of a mark lead to another way, for example the offline composer, another provider or a retry? → A: No. It is a final answer for this request. The person chooses what to do; nothing else starts by itself.

### Questions only the owner can answer

| No. | Question | Recommended answer |
|---|---|---|
| O1 | Build real marks, or remove the unused code? | **Answered 2026-12-23: yes, build.** The promise was public, and unfinished songs are what people most want to protect. |
| O2 | Does a mark also hold for a model on this computer? | **Yes.** One meaning is easy to trust. A weaker second mark can come later if people ask for it. |
| O3 | May the first version refuse every AI feature for a song with any mark, and learn to leave parts out route by route afterwards? | **Answered 2026-12-23: yes** ("at first a song with such a mark can't use AI at all"). It is smaller, easy to prove, and safe from the first day. The table below is the goal; a route refuses until its "leave out" is built and tested. |
| O4 | Section edit and Global change stay refused for a chart song with a marked part. Acceptable? | **Yes.** The model must return the whole chart. A chart with a part taken out needs an id of its own. |
| O5 | Older program versions can't open a song with a mark. Acceptable? | **Yes.** An older version would send the part without a word. Songs without marks aren't affected. |
| O6 | May the AI be told that something is private, without what or where? | **Yes.** Otherwise it takes the gap as silence and writes over it. |
| O7 | Are chord symbols left out where a marked track sounds, although this makes answers about harmony weaker? | **Yes** for the first version. |
| O8 | An assistant that can read files or run commands can read the song file itself. Is a clear sentence enough, or must the command line also hide marked parts when an assistant runs it? | **A clear sentence now**, and a separate id for the command line. The file itself stays readable in either case. |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Mark a part and trust it (Priority: P1)

A musician has a vocal line that nobody else may see yet. They mark the track as private. From then on no AI feature of
the program gets its notes, its name, or anything worked out from it. The mark is visible in the track list, the piano
roll and the list of private parts, and not by colour alone.

**Why this priority**: this is the promise itself. Without it nothing else has a meaning.

**Independent Test**: a song with recognisable material in one track ("canary" notes, name and text). Mark the track in
the window, use one AI feature with a stand-in model that records what it gets, and search the record for the canary.

**Acceptance Scenarios**:

1. **Given** a song without marks, **When** the person marks a track, a section, bars 9 to 12 of two tracks, or the whole
   song, **Then** the mark is shown at once, is listed in plain words, and is saved with the song (AC-1).
2. **Given** a marked track, **When** any AI feature is used, **Then** what the model gets holds neither notes, name nor
   anything worked out from that track, or nothing is sent at all (AC-2).
3. **Given** a marked part, **When** the person removes the mark, **Then** the program asks once, names what becomes
   visible to AI features, and only then removes it. An AI, an assistant or an automatic run can never remove or shrink a
   mark (AC-3).

---

### User Story 2 - Know before each send (Priority: P1)

Before anything goes out, the person sees one line about private parts: "No part of this song is marked private",
"Left out: Vocal; bars 9-12 of Bass and Keys", or "Not sent: Section edit needs the chart text, which holds private parts".

**Why this priority**: leaving something out without a word would give wrong AI answers that the person can't explain, and
a refusal without a reason looks like a fault.

**Independent Test**: for every window that starts a send, open it with each of the three kinds of song and read the line.

**Acceptance Scenarios**:

1. **Given** a song with a marked track, **When** the person asks a question about the song, **Then** the window names the
   parts left out before the send button can be used, and the shown text is the text that goes out (AC-4).
2. **Given** a song with a marked track, **When** the person starts a feature that can't work without the marked part,
   **Then** nothing is sent, nothing is counted as cost, and the message names the reason and what the person can do
   (AC-5).
3. **Given** an answer of the model that would change a marked part, **When** it arrives, **Then** that change can't be
   taken over; the marked part stays exactly as it was (AC-6).
4. **Given** a sentence of the person that names a marked track, **When** they want to send it, **Then** the program shows the
   name and asks first (AC-21).
5. **Given** a stored critique that was made before the mark, **When** a request would use it, **Then** it is left out and
   the person is told (AC-22).
6. **Given** a marked song is open, **When** the person starts New song with AI for a new song, **Then** it isn't refused and only
   what is typed there is sent.

---

### User Story 3 - The mark stays with the song (Priority: P1)

The person saves, closes, opens, undoes, makes a branch, merges, archives, and moves the song to another computer. The
mark is still there every time.

**Why this priority**: a mark that disappears silently is worse than no mark, because the person relies on it.

**Independent Test**: one song with one mark of each kind goes through every one of these steps; after each step the marks
are compared, and the canary test of story 1 is repeated.

**Acceptance Scenarios**:

1. **Given** a song with marks, **When** it goes through any of save, open, autosave recovery, undo, redo, restore of an
   older version, branch, merge, promotion of a draft, archive, backup or song-file export and import, **Then** every mark
   is still there and covers the same music (AC-7).
2. **Given** an older version or another branch in which the part wasn't marked yet, **When** an AI or an assistant reads
   that version, **Then** the part is left out there too (AC-8).
3. **Given** a mark that can't be read, or a song that says it has marks but holds none, **When** any AI feature is used,
   **Then** the whole song counts as private: every route refuses. Playing, editing and offline composing go on (AC-9).
4. **Given** a marked track, **When** the person duplicates it, copies notes from it, or makes an offline variation of it,
   **Then** the new place is marked in the same step and the person is told (AC-18).
5. **Given** a change that rebuilds the song and loses the place of a mark, **When** any AI feature is used, **Then** it is
   refused; settling gives the song one mark on the whole song, and AI features work again only after the person has removed that
   mark (AC-19).
6. **Given** a song with marks, **When** the person exports MIDI, sheet music, audio, chart or plan text, **Then** the file is
   complete and the program says that it has no protection; a chart or plan text with the fixed line is private as a whole
   when a program or server of MidiGenesis reads it (AC-20).
7. **Given** a song with marks, **When** a MIDI file is imported over it, **Then** the program asks: mark the new version private as a
   whole, or stop (FR-016).

---

### User Story 4 - Assistants and roles with tools (Priority: P1)

The person connected an assistant over MCP, or runs the Composer's roles with tools. These read the song piece by piece,
without a window for each read. They get the cleaned copy, whatever they ask for.

**Why this priority**: research found that these are the widest openings: a role with tools can read notes of any track,
and an assistant can read the whole score.

**Independent Test**: call every tool of both servers and every tool of every role on the canary song and search all
answers, error texts included.

**Acceptance Scenarios**:

1. **Given** a song with marks, **When** any tool or resource is read, **Then** no answer and no error text holds
   anything of a marked part (AC-10).
2. **Given** a song with marks, **When** an assistant asks for the whole score or the stored chart text, **Then** it is
   refused with a fixed sentence that doesn't say which part is private (AC-11).
3. **Given** a song that is private as a whole, **When** an assistant lists or opens songs, **Then** it can't open that
   song, and its name isn't given (AC-12).

---

### User Story 5 - Saved work is checked again (Priority: P1)

A request was saved yesterday, or a run waits for the usage limit to reset. Today the person marks a part private. The
saved request must not go out as it was written.

**Why this priority**: a request written before the mark would send the part although the person has marked it.

**Independent Test**: save each kind of unsent request, set a mark, continue. No request with the canary reaches the
stand-in model.

**Acceptance Scenarios**:

1. **Given** a saved, unsent request, **When** a mark was added after it was saved, **Then** the send is refused, and
   the person is offered to write the request again from the song as it is now (AC-13).
2. **Given** a running conversation of a role with tools, **When** the person sets a mark, **Then** the run stops before
   its next request and says why (AC-14).
3. **Given** a part that went out before it was marked, **When** the person marks it, **Then** the program says that
   earlier sends can't be called back, and names those it has a record of (AC-15).

---

### User Story 6 - Songs from before (Priority: P2)

A person with hundreds of songs updates the program. Nothing changes until they set a mark.

**Why this priority**: most songs have no mark, and nothing may change for them; but no private part is at risk there.

**Independent Test**: open, use and save songs of every stored form; compare files and requests with those of today.

**Acceptance Scenarios**:

1. **Given** an older song, **When** it is opened, used with an AI and saved, **Then** it counts as "no part marked", the
   file and the request text are the same as today, byte for byte, and the line before the send says "No part of this song
   is marked private" (AC-16).
2. **Given** a song with a mark, **When** a program version from before this feature opens it, **Then** that version
   refuses it as too new. It can't send the marked part by not knowing the mark (AC-17).

### Edge Cases

- A note starts before a marked bar and sounds into it, or starts in it and sounds out of it: it belongs to the marked part.
- A marked part is copied, duplicated, moved or used as the source of a variation: the new place is marked too, in the
  same step, and the person is told.
- Bars are inserted or deleted before a marked range: the range moves with the music. Bars inserted inside it are marked.
- A marked track is deleted by the person: the mark goes with it. Undo brings both back.
- A song is rebuilt (plan compiled again, chart refreshed, MIDI file imported again, merge) and the marked track can't be
  found again: the whole song counts as private; settling gives it one mark on the whole song, which only the person removes.
- Two branches marked different ranges with the same mark: both ranges are kept after a merge.
- A motif, a chord guessed from the notes, a tempo change or a text event comes from a marked part: it is left out too.
- The remaining material is empty, for example because all tracks are marked: the route refuses.
- The person's own sentence names a private track ("make it like Vocal"): the program shows this before the send and asks.
- A track has the same name as a private one, or a private track is called "bass": names are left out by what they belong
  to, not by a search for the word.
- A model's repair request, a lock refusal or a checker's message is written from the full song: it must be written from
  the cleaned copy when it goes to an AI. The person may see the full message.
- Two programs have the same song open and one sets a mark: the other one uses the new mark at its next send.
- The person sets a mark and presses undo: the mark stays. The program says that a mark is taken away only with "remove".
- A request is written from song A, the person opens song B and then sends: the marks of song A count.
- A song is opened, marked and closed while a run for it still waits: the run is refused, because the marks of a closed song are read from the
  song itself, and a song that can't be found any more counts as private.
- Marked notes are copied and pasted into another song: the new place is marked there, or the other song is.
- A new song is made from this one, or a copy is saved under another name: the marks go along.
- A question to an AI holds a critique, a brief or an example that was made from a song with marks: refused in stage 1.
- An answer arrives for a request that was sent before the mark was set: it can be read, but nothing of it can change the
  marked part.
- Marks on overlapping parts: the marked part is all of them together. Removing one leaves the others.

## What each route does

**In stage 1 (built now) every row that uses a song of the person refuses, for every kind of mark.** R3, R4 and R5 refuse as well when they are
asked from inside a marked song: the sentence and the brief belong to that song and are stored in it. R10 and R11 go on as before, because they send
nothing of the song; R10 refuses a text that comes from a marked song. **New song with AI** started for a new song beside a marked song, not from
inside it, sends only what is typed there and is not refused. Words that hold the text of a marked song (its line `midigenesis-private`) are
refused on every route (`private.text`). The table shows the goal of stage 2.

"Part" is a mark on a track, section or bars. A mark on the whole song, and a mark that can't be read, make every route
that uses the song refuse. The table is the goal. A route whose "leave out" isn't built and tested yet refuses for every song with
a mark (owner question O3).

| Route | What it sends today | With a marked part |
|---|---|---|
| R1, R2 **AI verbs**, Ask (Claude API, Claude Code) | Whole song as chart text or notes, names, locks, critique | **Leave out.** The song goes as notes of the cleaned copy, never as chart text. Refuse if the chosen section is marked. |
| R1, R2 **AI verbs**, Section edit and Global change | Whole chart text | **Refuse.** The model must give back the whole chart, and a chart without the marked part would delete it. |
| R3 **New song with AI**, Create, and its repairs | The sentence and the brief; the AI's own chart | **Unchanged**: no song of the person. A brief filled in from a song follows that song's marks. |
| R4, R5 **Compose with AI**, *Generate > Compose...* | Prompt and settings | **Unchanged**: no song content. Settings taken from the open song come from the cleaned copy. |
| R6 **AI Regenerate, Vary, Revise** | Notes and names of the chosen tracks and bars | **Refuse** if the chosen part touches a marked part. Otherwise **leave out** neighbouring notes, names and locks of marked parts. |
| R7 Roles of the Composer, first text | Findings, chords, section names | **Leave out**: written from the cleaned copy. |
| R7 Roles, tools | Notes of any track, plan with title, chart | **Leave out** in tools that give notes or numbers. Tools that give the plan or the chart text, or store a whole song, aren't offered. |
| R8 Critique with a local model | Findings with track names | **Leave out**: measured again on the cleaned copy. |
| R9 Critique of a plan file | The whole plan file | **Refuse** if the file comes from a song with marks. |
| R10 Song batches | Brief, instructions, example chart | **Unchanged** for texts without a song. **Refuse** a brief or example taken from a song with marks. |
| R11 Connection check | One fixed sentence | **Unchanged.** |
| R12 MCP servers | Whatever the assistant asks for | **Leave out** in answers with notes, names or numbers. **Refuse** whole score, chart text, plan text, exports, and changes to marked places. |
| Any route not in this list | - | **Refuse** until it says what song content it sends. |

The reason for each "refuse" is given in research.md D9.

Not routes, checked in the code of the joint branch: looking for a model on this computer, connecting a key, the model list and the version and help
questions to Claude Code hold no song. The hand-over preview, stored prompts and the exported draft package stay on this computer. Drafts
joined from several AI answers, AI answers kept in a file and the roles of the Composer send through the routes above and have no way of their own.

## What stage 1 builds

| Stage 1, now | Stage 2, later (MG-4343 to MG-4345) |
|---|---|
| Marks: set, see, remove, keep (FR-001 to FR-004, FR-010 to FR-019) | The cleaned copy (FR-005 to FR-009 as far as they say what is left out) |
| Every route with song content refuses a song with any mark (FR-020 to FR-024, FR-029, FR-031 to FR-033) | Route after route leaves marked parts out |
| The line before the send says that nothing is marked, or why nothing is sent (FR-025) | The line names what was left out; the question about a marked name in the person's words (FR-026) |
| An answer of an AI that was asked for before the mark can't change a marked part (FR-027); texts from before the mark aren't used (FR-028) | Answers beside marked parts |
| Earlier sends are named (FR-030); public texts (FR-034, FR-036, FR-037); tests (FR-035) | Changed texts and tests; the record counts what was left out (FR-029) |

In stage 1 a sentence of the person can't leak a marked name, because a song with a mark sends no sentence either. FR-026 and AC-21 therefore belong to stage 2.

Stages of the criteria: AC-4, AC-21, the second half of SC-007 (the tracks and bars left out) and SC-008's same request text belong to stage 2;
in stage 1 SC-008 holds because both songs are refused with the same sentence. Every other SC and AC belongs to stage 1, where a refusal sends
nothing.

## Requirements *(mandatory)*

### Functional Requirements

**Setting and showing marks**

- **FR-001**: A person MUST be able to mark as private: one or more tracks, a section, a range of bars on all or on chosen
  tracks, and the whole song. This MUST work in the window by mouse and by keyboard, and on the command line. Every mark is listed in
  plain words with its bars and tracks.
- **FR-002**: Marks MUST be visible in the track list, the section view, the piano roll and the list of private parts, with a
  sign and a text for screen readers, not by colour alone.
- **FR-003**: Only a person's own act MUST change, remove or settle a mark. Setting one is also allowed to a command in an
  assistant's session and to the program when it protects copies or lost places, because it only protects more. An AI answer, a role, an assistant, an autonomous
  run or a merge can never remove or shrink one. In the window, removing asks once and names what AI features can see
  afterwards. On the command line, removing needs its own confirming word, and the record says who ran it. Setting and
  removing act on the whole song in one step: every branch of the person gets the change, and drafts that wait for a decision follow it without
  a new version. A command run by an assistant's session can't remove a mark.
- **FR-004**: The place where a mark is set MUST say in one sentence what a mark does and does not do: it stops AI features;
  it doesn't encrypt the file, hide the part from people who get the file, or call back what was sent before.

**What a mark covers**

- **FR-005**: A mark covers:
  - all notes that sound in its place, also partly, and the controller and text events in it;
  - the name and the settings of a marked track; the name, kind, energy and tension of a marked section, and of every section
    that touches bars marked on all tracks;
  - tempo changes and text in bars marked on all tracks; chord symbols in every bar marked on any track, and wherever a
    marked track sounds;
  - everything worked out from these: note counts, ranges, measured values, findings, motifs, guessed chords, chart and
    plan text, engine records, locks and their reasons, version reasons and scopes, stored critiques and summaries,
    comments and text events.
- **FR-006**: Anything that a route sends about a song MUST be worked out from the cleaned copy. It isn't enough to remove
  names or numbers from a text that was made from the full song. This includes fingerprints and version tokens: a
  fingerprint of the full song never goes out for a song with marks.
- **FR-007**: The numbering of nameless tracks ("bass 1", "bass 2"), note numbers and counts in an AI text MUST NOT have
  gaps or totals that show how many parts or notes were left out.
- **FR-008**: What an AI may still learn MUST be limited to this, and the guide says so: that something in the song is private;
  tempo, metre and key of the parts that aren't marked; the metre of marked bars when later bar numbers need it; and,
  for bars marked on all tracks, that these bar numbers are missing. The AI gets one fixed sentence: "Parts of this song
  are private and are not shown. Do not ask for them, and do not take a gap as silence." It has no name, number or place. If stage 2 gives an assistant the neutral version handles and
  times of FR-032, they join this list then; stage 1 sends neither. Last item: for an assistant or role that tries to change a
  place, that this place is private (FR-032).
- **FR-009**: A song-wide mark also covers the title, the file name, the brief and everything stored about the song.

**Storage and life of a mark**

- **FR-010**: Marks MUST be stored inside the song, so that saving, autosave, recovery, backup, archive, song folder and
  song-file export and import carry them without a separate file. A mark counts at once. In a song workspace it is stored
  at the moment it is set. In a plain song file it goes into the recovery copy at once and into the file at the next save,
  and the program says so; the person's file is never written without a save.
- **FR-011**: Undo, redo and restore MUST never remove a mark. A mark that exists now and also in the version returned to takes
  that version's place in the music; a mark that exists only now stays; a mark that exists only in that version comes back.
- **FR-012**: The present marks of all branches together protect every branch, also one that starts from an older version that has none (FR-013).
  A version, draft or candidate that is saved as a file or song of its own, or promoted, takes all present marks with it. A merge or promotion MUST keep the marks of both sides. If the same mark has two
  places, both are kept. The merge report names marks that came from the other side.
- **FR-013**: A mark MUST hold for the whole history: when an AI or assistant reads any version or branch, the marks of that
  version and the present marks of every branch apply together.
- **FR-014**: Inserting, deleting, moving and copying music MUST keep marked music marked. Copies, duplicates, moved notes and
  offline variations of a marked part are marked in the same step, and the person is told. This holds for a copy into
  another song and for a new song made from this one too.
- **FR-015**: If a change that rebuilds the song (compile, chart refresh, file import, merge) can't find a marked place again,
  the whole song MUST count as private. When the person settles it (FR-017), it gets one mark on the whole song; AI features
  work again only after the person has removed that mark. The deletion of a marked track by the person isn't such a case.
- **FR-016**: Files that can't hold marks (MIDI, sheet music, audio, chart and plan text) are still exported in full, because
  the person asked for them. The export MUST say that the file has no protection, and chart and plan text MUST carry one
  fixed line "from a song with private parts". The program and its MCP servers treat a text with this line as private as a
  whole. Importing a MIDI file over a song with marks asks: mark the new version private as a whole, or stop.

**Missing, damaged and old**

- **FR-017**: If marks can't be read, have an unknown kind, or are missing although the song says that it has some, the whole
  song MUST count as private. The person sees which song and why, and how to settle it. Settling
  replaces the unreadable or lost marks by one mark on the whole song; it never opens anything. Work without AI isn't blocked.
- **FR-018**: A song without marks MUST stay byte for byte the same in its file, its content fingerprint, every request text and
  every MCP answer, compared with the program before this feature. Songs from before this feature count as "no part marked".
- **FR-019**: A song with a mark MUST be stored so that program versions from before this feature refuse to open it.

**At the send**

- **FR-020**: Every route MUST behave as in the table "What each route does". Until its "leave out" is built and tested, it
  refuses every song with a mark.
- **FR-021**: Each route MUST ask for the marks before it asks for consent, books cost or uses the network, and one common check MUST run directly before each send, on every route, for models on the internet, on another computer of
  the network and on this computer alike. It refuses a request that doesn't say which song content it holds and from which song, whose song can't be found, or whose marks differ from the
  present marks of the song. A new route that forgets to say it is refused.
- **FR-022**: The same check MUST run for saved requests, waiting role tasks, resumed runs, retries, repeats of an uncertain
  request and batches, at the moment of the send. A saved request made before a mark was set is refused, stays saved and
  can be written again.
- **FR-023**: A refusal by the check MUST send nothing, count no cost and no call, keep the person's work, and name the reason
  with a stable code. It never starts the offline composer, another provider or a retry by itself.
- **FR-024**: Setting a mark MUST stop a running conversation with an AI on this song before its next request, because
  earlier turns can hold the part. A request already on its way can't be called back; the program says so.
- **FR-025**: Before each send the person MUST see the line about private parts (story 2) on every route that has a window, also
  on those that don't show the text. On the command line it is printed before the send. For a run with many requests it is
  shown at the start and again when the marks change. The line is never part of the text sent.
- **FR-026**: If the person's own words hold the name of a marked track or section, the program MUST show this and ask before
  the send. It doesn't change the person's words.
- **FR-027**: Answers and proposals of an AI MUST NOT change a marked part. A part added by an AI goes beside it. A check on
  the full song (for example a clash with a private part) is shown to the person only, never sent back to the AI.
- **FR-028**: Stored critiques, summaries, candidates and AI answers used in a later request MUST have been made with the
  same marks; otherwise they are left out and the person is told.
- **FR-029**: In stage 1 the local record of each refused send MUST say that it was refused because of marks, without their
  content. In stage 2 (leave out only the marked parts, MG-4343 to MG-4345) it MUST say how many parts were left out and under
  which marks, without their content.
- **FR-030**: When a part is marked, the program MUST say that earlier sends can't be called back and name the recorded sends of
  this song (date, route), or say that none is recorded.

**Assistants over MCP**

- **FR-031**: Both MCP servers MUST read songs only through the cleaned copy. This holds for tools, resources, lists,
  comparisons, error texts and refusals.
- **FR-032**: For a song with a mark, whole score, stored chart text, plan text, exports and whole-song proposals MUST be
  refused with one fixed sentence without a name or place. A change to a marked place gets the same sentence each time; the
  person can see the attempt and the place in the local record. In stage 2, history gives only neutral version handles and times;
  in stage 1 history is refused like every tool that can hold song content.
- **FR-033**: A song private as a whole, or whose marks can't be read, MUST NOT be opened or listed by name. Stored notes on its
  title aren't given.
- **FR-034**: The MCP guide, the server's introduction and the place where marks are set MUST say that an assistant with its own
  access to files or a command window can read the song file directly, and that a mark can't stop that.

**Proof and texts**

- **FR-035**: For every route R1 to R12, both servers and every role tool, one automatic test with canary material MUST show that
  nothing of a marked part reaches the stand-in model or the answer, and one planted fault MUST make that test fail; this holds for every route added
  later too. The callers that state "no song" MUST be a fixed list with a reason for each; a new or a changed one MUST fail a test
  (`policy.private_no_song`), so that none states it but sends song content.
- **FR-036**: The public pages, the settings text and the consent question MUST describe exactly this behaviour, and only from
  the version on in which all routes obey the marks. Until then they say that parts can't be marked.
- **FR-037**: The setting of marks MUST NOT be offered to people before every route obeys them. A route that refuses every
  song with a mark obeys.

### Public texts

| Page or text | Names the behaviour today | Changes with this feature |
|---|---|---|
| `docs/guides/privacy-security.md` | "What is sent and what is not" (on main still the old promise; the corrected text is on a branch), row T32, row "Private tracks and regions are never shared" | Yes: how to mark, the table of routes in short, what an AI still learns, the limits |
| `docs/guides/ai-composer.md` | "Tracks and regions you mark private are ..." (corrected on the same branch) | Yes: the line before the send, and what is refused |
| `docs/mcp/README.md` | Nothing on private parts | Yes: what an assistant gets for a song with marks |
| `docs/cli/README.md` | Nothing | Yes: the commands |
| `docs/architecture/threat-register.json` | Names private tracks as a protection that is in place | Yes: the new proof, or "open" until then |
| Settings text and consent question in the program | Nothing on private parts | Yes, together with MG-4324 |

### Key Entities

- **Private mark**: number, kind (song, track, section, bars), place (tracks, bars), who set it and when. No content of the part.
- **Mark state of a song**: none, some, whole song, or unreadable (counts as whole song).
- **Cleaned copy**: the song without its marked parts, with its own numbering, and a local-only list of what was left out.
- **Statement of content**: what each request says about itself: no song, or which song, which version and under which marks.
- **Private line**: the sentence shown to the person before the send.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a song with canary material in every kind of place (notes, names, motif, chord, comment, text event, version
  reason, lock reason, stored critique), 0 canaries arrive on 12 of 12 routes, in 100% of the tools of both MCP servers
  and in 100% of the role tools.
- **SC-002**: Every one of these tests has a planted fault, and 100% of the planted faults are caught.
- **SC-003**: After each of the 13 steps of AC-7, 100% of the marks are present and cover the same music.
- **SC-004**: Songs without marks: 0 changed bytes in saved files, fingerprints, request texts and MCP answers on the whole set of stored
  test songs.
- **SC-005**: Damaged marks: in 100% of at least 20 kinds of damage, every route refuses, and playing and saving still work.
- **SC-006**: A request without a statement of content is refused on 100% of the entry points that can send.
- **SC-007**: A person can mark a track in at most 3 steps by mouse and by keyboard, and before each send the window
  names 100% of the tracks and bars that are left out.
- **SC-008**: Two songs that differ only inside their marked parts give the same request text and the same tool answers on every
  route (apart from times and neutral version handles, which only stage 2 gives).
- **SC-009**: The check before a send adds at most 50 ms for a song of 10,000 notes.
- **SC-010**: For 100% of the refused sends the local record says that marks were the reason and holds nothing of their content (FR-029).
- **SC-011**: The pages of the table Public texts and the place where marks are set say what FR-034 and FR-036 ask (checked by reading).

## Assumptions

- "AI" includes models on this computer (owner question O2) and an approved server on another computer of the network.
- Stage 1 needs neither MG-4323 (shown text is the sent text) nor MG-4314 nor MG-4315: a song with a mark sends no text at all. Stage 2 needs MG-4314, MG-4315 and MG-4323, and for assistants MG-4322.
- One thing can't be stopped: Claude Code continues an answer by itself inside one started request. A mark set meanwhile stops the next request, not this one.
- MidiGenesis protects what it sends itself. It can't protect a file that a person gives away or that another program reads.
- The faults in MG-4314 (nothing cut silently), MG-4315 (names and title follow their settings), MG-4322 (whole score over
  MCP), MG-4323 (shown text is the sent text) and MG-4324 (settings text) have ids of their own. Stage 2 needs MG-4314, MG-4315 and
  MG-4323, and for assistants MG-4322; this feature doesn't repeat them.
- The existing unused functions for a limited context and its list of excluded bars aren't used. They look only at where a note
  starts, and they send chords and section names of marked bars. They stay in the library, because the open item MG-3941 names them;
  no page or text calls them the protection of private parts (MG-4342).
- Single notes can't be marked; a range of bars on one track is the smallest part.
- Offline composing, analysis, playing and rendering on this computer use the full song, as today.
- Marks don't follow a song into programs of others, for example a DAW.
