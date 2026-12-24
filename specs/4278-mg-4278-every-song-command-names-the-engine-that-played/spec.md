# Feature Specification: Every song command names the engine that played (MG-4278)

**Feature Branch**: `feat/mg-4278-every-caller`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4278, with the ruling of the research session of 2026-12-23. When an engine cannot write a part in a section, another
engine writes it, or the section stays silent, and the compiler gives a warning. MG-4274 made one shared list of such cases and gave it to
the assistant tools, the search and best of n. The other callers of the compiler still read only errors. A person who applies a plan in the
studio window reads how many tracks and notes were made, and doesn't learn that the engine they chose never played.

Words used here, as in MG-4274: the **asked** engine is the one named by the plan, the request or the edit. The engine that **played** is the
one that wrote the notes. A **swap** is one part in one section where the two differ, or where nobody could write it and it is silent.
A **caller** is a place in the program that has a plan, a request or an edit made into notes.

## Clarifications

### Session 2026-12-23

No person was asked; each answer is the careful choice that can be taken back later.

- Q: Does an answer read by a registered experiment get the number? → A: Not when the answer exists for an experiment (FR-006); those give the list only. The song and plan commands are made for people; the experiments that call them read single named fields, so they get the number.
- Q: A song is created in steps with several calls. Does a later call tell the swaps of the step that made the notes? → A: Yes. The record of the running flow keeps the list and the number when the notes are made, and later calls give them again. Records made before this feature have neither, and then nothing is said.
- Q: May the swap text go into the stored summary of a staged change? → A: No. The summary is part of the song's history. The swaps stand beside it and are shown with it.
- Q: How does the window show a plan with many swaps? → A: The first three, then the number of the others.
- Q: What does the line of a track in `generate` look like when several engines played? → A: The asked engine stays where it is, and the engines that played follow, each once, in the order of the sections; when nobody could write one of the sections, "silent" stands last.
- Q: Do `studio analyze --seeds` and `studio metrics --seeds` get a new field also when no engine was switched? → A: Yes, `engine_swaps_by_seed`, always, one entry for each listed seed, also with the number 0; without `--seeds` nothing is added (ruling of the research session, 2026-12-23). It is the second exception from "the same bytes as before", beside `engine_swap_count`.
- Q: Does this change a recorded result of an experiment? → A: No, by research's reading: "E01, E02, E09 and E58 take only `values` from the answer to `metrics --seeds`", and "The answers stored in `recorded/` will differ by this field in a new run. `mg_evidence reproduce` leaves them out."
- Q: What does a missing `engine_swaps_by_seed` mean in `studio critique consistency` and `studio analyze seeds`? → A: No swap, because these two always look. Elsewhere a missing field means that nobody looked, so the description of the field says it there (FR-006).
- Q: Who tells the swaps of an album that is made in the album loop panel? → A: MG-4262, which also owns the command behind it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio window says which engine played (Priority: P1)

A musician loads a plan in the composer workbench that asks for a walking bass in a range of seven semitones. The window says that the plan was
loaded. The musician hears a fixed pattern and does not know why. In the plan editor the same plan is refused before it is applied, and the
refusal names the engine. But this check tries only one fixed seed. A plan whose engine works with that seed and fails with the one the
musician chose is applied, and the window says nothing.

**Why this priority**: most people use the program through this window, and here they decide what to keep.

**Independent Test**: apply, load and run such a plan in the window and read what the window shows.

**Acceptance Scenarios**:

1. **Given** a plan that passes the check and has a part whose asked engine cannot write it with the chosen seed, **When** it is applied in the plan
   editor, with or without a song workspace, **Then** the message after applying names the part, the section, the asked engine and the engine
   that played.
2. **Given** a plan with a part whose asked engine cannot write it, **When** it is loaded in the composer workbench, **Then** the message after
   loading names the same.
3. **Given** the plan of scenario 2, **When** a composer session is started or resumed with it, **Then** the session panel names the swaps of the song
   that the session starts from.
4. **Given** a running session, **When** a role proposes a change whose new notes come from another engine than the one it asks for, **Then** the
   line of that proposal says so before the person decides.
5. **Given** a set of songs made in one go by the program's batch function (no window calls it so far, FR-007), **When** it ends, **Then** each song with a swap has it beside its result.
6. **Given** a plan without a swap, **When** any of this is done, **Then** the messages are the ones of before, letter for letter.

---

### User Story 2 - The commands say which engine played (Priority: P1)

A person or a script makes and checks songs with commands. The answer names the engine that played, in text for people and as fields for
scripts.

**Why this priority**: scripts and assistants build on these answers, and research reads its results from them.

**Independent Test**: run each command with a plan that has one swap and read the answer.

**Acceptance Scenarios**:

1. **Given** a plan with a swap, **When** it is previewed or applied to a song, or a song is created from a brief that leads to it, **Then** the
   answer lists the swaps and gives their number.
2. **Given** an edit file that has a section written again by an engine that cannot, **When** it is applied to a plan file, **Then** the receipt
   lists the swap and gives the number.
3. **Given** `generate` with an engine named for a part, **When** another engine played in some or all sections, **Then** the line of that track
   names the asked engine and the engine or engines that played.
4. **Given** several songs or versions in one answer (batch, seeds, attempts, rounds), **When** some have a swap, **Then** each has its own list.
5. **Given** a command of the lab or of an experiment that makes a song from a plan or a piece, **When** a swap happens, **Then** its answer lists it.
6. **Given** any of these without a swap, **Then** the answer is byte for byte the one of before, apart from `engine_swap_count` with 0 where it is
   given and from `engine_swaps_by_seed` in the two commands that measure over listed seeds (FR-011).

---

### User Story 3 - A model learns that its draft would not play as asked (Priority: P2)

A language model works as a role on a song and checks its draft before it proposes it. Today it hears "accepted" and tells its person that
the bass walks.

**Why this priority**: the person still sees the swap in the review (story 1), but the model's own words would be wrong.

**Independent Test**: check and propose a draft with a swap and read the answers.

**Acceptance Scenarios**:

1. **Given** a draft with a swap, **When** the model checks it or proposes it, **Then** the answer lists the swap and gives the number.
2. **Given** a task that shares only statistics of the song, **When** the model checks the same draft for two songs that differ only in their
   notes, **Then** both answers are the same, and no reason text and no pitch of the song is in them.

---

### User Story 4 - A new caller cannot stay silent (Priority: P2)

A developer adds a command that compiles a plan and looks only for errors. A test fails and says which rule was broken.

**Why this priority**: without it the fault returns with the next command.

**Independent Test**: add such a caller and run the test.

**Acceptance Scenarios**:

1. **Given** the program as it is, **When** the test runs, **Then** it passes, and its list holds every caller with the way it tells a swap, or
   the reason why there is nobody to tell.
2. **Given** a new caller that is not in the list, **When** the test runs, **Then** it fails and names the file.
3. **Given** a caller that the list says tells the person, **When** the telling is taken out, **Then** the test fails and names the file.

---

### User Story 5 - The asked engine is called the asked engine (Priority: P2)

Somebody looks up later which engine is behind a part of a saved song. The song stores the engine that was asked for.

**Why this priority**: the stored text is right only when people know what it means.

**Independent Test**: read the summary of a song with a swap, its description, and the public page.

**Acceptance Scenarios**:

1. **Given** the tool that sums up a song, **When** its description is read, **Then** it says that the engine of a track, and the list of engines
   with their bars, are the engines that were asked for, and where to learn which engine played.
2. **Given** the public page about engine limits, **When** somebody looks for the meaning of the engine names in a saved song, **Then** it says that
   they are the asked engines.

### Edge Cases

- A plan with many swaps: the window shows the first three in the message and the number of the others; the diagnostics or notices hold them
  all. Commands list all.
- The plan editor, the plan commands, the song command and the preview of a fix check a plan first and refuse it when an engine fails with seed 1.
  Such a refusal names the engine and stays as it is. A swap reaches these places only when the engine fails with another seed.
- The same plan is previewed and then applied: both list the same swaps.
- A plan is applied and refused, for example because of a lock: nothing was written, so no swap and no number is told.
- A song is composed several times to find the best attempt: each attempt keeps its own list, the kept one is told as the song's.
- The compiler is used only to measure or to check a plan, and no song and no engine name is given to anybody: there is nobody to tell. The list
  of callers says so with the reason.
- A composer session is opened again only to look at it: no notice, because its saved record has never held swaps. When it is resumed, its plan is
  played again, and the panel names the swaps of that plan.
- A window message from an earlier plan does not stay when the next plan has no swap.
- Another place in the window has told a swap already (making a song from a prompt or a brief, MG-1696): it stays as it is and is not told twice.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every place that tells a swap MUST use the shared list of MG-4274; no second way of finding swaps is made.
- **FR-002**: The studio window MUST tell the swaps after a plan is applied in the plan editor (with and without a song workspace), after a plan is
  loaded in the composer workbench, when a proposal of the workbench is compared, when a fix is previewed in the plan editor, and when a composer session starts from or resumes a plan.
- **FR-003**: A staged change MUST carry the swaps of the notes it would write, and the session panel MUST show them in the line of that proposal.
- **FR-004**: The window's text MUST name the part, the section, the asked engine and the engine that played, or say that the part is silent.
  It MUST show at most three in one message, followed by the number of the others.
- **FR-005**: These answers MUST give the list and the number: plan preview, plan apply, song create (for the song and for each attempt), analysis
  over seeds (for each seed), the command of the whole-song workflow (its tool is part of MG-4274), the preview of a fix,
  the receipts of a plan edit and of a fill, and the two commands that measure a plan by playing it (contrast between sections, effect of directions).
  The two commands that add a plan as a track of an album belong to MG-4262.
- **FR-006**: These answers belong to experiments. They MUST give the list, and MUST NOT get the number: the critique loop of the lab, the other lab
  commands that play a plan (planting and finding faults, ranking a pool for each song, critic ablation, quality-diversity search, seam table for each seed),
  the seed variance command, the comparison of two plans over seeds (for each plan and each seed with a swap) and the consistency check (for each
  seed with a swap), the revision arms (for each round) and the album arm with a shared
  bible (for each song).
  Where only the seeds with a swap are listed, the description of `engine_swaps_by_seed` MUST say that a missing field, or a missing seed, means no swap.
- **FR-007**: Commands that answer in lines of text MUST print one line for each swap: batch (for each song) and the check that makes a package's
  song again. The function that makes a set of songs in one go MUST give the list beside each song (no window calls it so far). The text answers of the
  whole-song workflow, the preview of a fix and the two measuring commands MUST print the lines too. The staged register fix answers with one line of text;
  it MUST carry the notice of FR-004 there, and has no number.
- **FR-008**: `generate` MUST name both engines in the line of a track when another engine than the asked one played in at least one section: the
  asked engine first, then each engine that played, once, in the order of the sections, and "silent" last when nobody could write one of them.
- **FR-009**: The check of a model's draft and the answer to its proposal MUST give the list and the number. Under the statistics-only scope they MUST be
  worked out without the song's notes and MUST leave out the reason and every pitch.
- **FR-010**: One test MUST hold a list of every caller of the compiler and of the song generator, each with the way it tells a swap or the
  reason why there is nobody to tell. It MUST fail for a caller that is not in the list, for a listed caller that no longer exists, and for
  one that is listed as telling and does not use the shared list.
- **FR-011**: Without a swap, every message, answer, record and file MUST be byte for byte the one of before, with two exceptions: `engine_swap_count` with 0 in the
  answers of FR-005 and FR-009, and `engine_swaps_by_seed` in `studio analyze --seeds` and `studio metrics --seeds`, which has one entry for each listed
  seed, also when its number is 0. Without `--seeds` these two commands add nothing.
- **FR-012**: Notes MUST NOT change. A stored record MUST NOT be rewritten, and what a saved song stores about its engines stays as it is.
- **FR-013**: Nothing new is sent to a provider except the list and the number in the answer to a model's own check or proposal (FR-009).
  No new request, no new consent and no new right comes with this feature.
- **FR-014**: The musical core MUST stay free of the user interface and of the network.
- **FR-015**: No description, label or public page may present the engine that a saved song stores (`engine.<part>`, `engines.bars.<number>`, the engine of
  a track) as the engine that played. Each place that reads the two fields MUST be listed, and its wording MUST say "asked".
- **FR-016**: The same plan MUST give the same list from a command and from the tool for assistants that does the same work.
- **FR-017**: A later call of the same song flow MUST give the list and the number that were recorded when the notes were made; a flow recorded before
  this feature gives neither.
- **FR-018**: The stored summary of a staged change MUST stay as it is; its swaps are kept beside it.
- **FR-019**: The public page about engine limits MUST say which commands and which places in the window tell a swap, and that the
  `engines` in the manifest of an exported package are the asked engines.

### Key Entities

- **Swap**: as in MG-4274: part, section, first and last bar, asked engine, engine that played (none when silent), reason code, reason.
- **Caller entry**: file, what it calls and how often, whether it tells, and the reason when it does not.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every place in FR-002, FR-003 and FR-005 to FR-009 a test makes a swap in the way a person would and finds both engines in the
  message or answer; each such test fails without this feature.
- **SC-002**: 100% of the callers in the program are in the list of the test, and none of them is without a way to tell or a reason.
- **SC-003**: The answers of the same commands for a plan without a swap are equal byte for byte before and after, once `engine_swap_count` and the
  `engine_swaps_by_seed` of `studio analyze --seeds` and `studio metrics --seeds` are taken out.
- **SC-004**: No stored hash of a song, a record or a report changes.
- **SC-005**: None of the places that read the two stored fields calls the asked engine the one that played or wrote the notes.

## Assumptions

- The routes in the window that make a song from a prompt or a brief tell a swap already (MG-1696); they stay as they are.
- The auto album and its loop are the work of MG-4262. The list of callers names MG-4262 in their rows.
- The album loop panel shows what the auto album tells; it belongs to MG-4262.
- The docked album panel's "Add track" with a plan ("Track MGL plan", album_panel.cpp:119, :145, :241) makes notes from a plan and
  is an engine caller. That the panel drops the reply's warnings and swaps after "Add track" (album_panel.cpp:207-256) is MG-4453.
- What a saved song stores about engines was decided by the research session on 2026-12-23: it stays the asked engine.
- The answers of FR-006 are read by registered experiments (E48, E56) or are arms of an experiment themselves.
- The adherence check plays a plan only to know its bars and chords and throws the notes away. It has no engine to name, so nobody is told.
- Programs used only by developers and by research to check evidence are in the list of callers too, so that nothing is overlooked.
- The benchmark of running times uses fixed plans and gives no song; it has nobody to tell.
