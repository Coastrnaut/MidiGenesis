# Feature Specification: Make only the missing sections of a stopped song (MG-4389)

**Feature Branch**: `feat/mg-4389-continue-a-stopped-song`

**Created**: 2026-12-23

**Status**: Draft

**Input**: Ledger row MG-4389: "Row D (RP-598). A song that was stopped by its time limit keeps its finished sections and lists the missing ones (MG-1631), but nothing takes that list: the person starts again from the beginning."

## The fault today *(read, not reproduced)*

| # | What happens | Where |
|---|---|---|
| 1 | After a stop the command prints the parts that are missing and ends. No command takes the list or the draft; the next `compose` starts from the beginning and writes new drafts | `src/cli_ws/ws_cli.cpp:2499-2508`, `:2529`; every start composes and stores a new plan draft: `src/orchestration/full_song_workflow.cpp:625-652` |
| 2 | The list and the request (style, seed, form, brief) exist only in the output of the command. The song folder keeps the notes that were written, but not what is missing or what was asked for | `TimeStop`, `include/midigenesis/orchestration/full_song_workflow.h:216-222`; the record is formed at `src/orchestration/full_song_workflow.cpp:888-918` and is not stored |

**What the row does not say, and what matters for this feature: this command sends nothing.** `compose` works with the built-in engines only (`src/cli_ws/ws_cli.cpp:2365`: "no provider: the product route is offline only"), and so does its twin for AI clients, `song.compose_draft`. The
whole-song workflow knows ways that ask an AI, but nothing in the studio or the commands calls them (the only callers in `src` are `src/cli_ws/ws_cli.cpp:2461` and `src/mcp/tools/song_workspace_tools.cpp:312`). Making the missing parts therefore costs nothing and needs no new text for an AI. What a
person would have to approve if this becomes possible with an AI is written down in [contracts/approval.md](contracts/approval.md); until then such a draft is refused and nothing is sent.

**The order in which a song is written.** The parts are written stage by stage (chords and lead, bass and drums, all others), and in each stage first every second block of 8 bars, then the blocks between them. So the sections do not become complete from left to right, and "missing"
is often half a section of one track. In a song of four sections with 16 bars each, a stop during the last track leaves sections 1 and 2 complete and a part of sections 3 and 4 missing: the case of the ledger row.

## Clarifications

### Session 2026-12-23

No person was asked by this session. Each answer is the careful and reversible default.

- Q: What does the person type? → A: `midigenesis_ws compose DIR --continue BRANCH`, with the draft that the stop named. The stop prints this line ready to use. No draft is guessed.
- Q: May the song options (brief, style, seed …) be given again? → A: Yes, if they ask for the same song; people repeat the last line and add to it. If one differs, the command is refused, names it, and writes nothing.
- Q: A newer version of the program would write another song from the same request. What then? → A: Refused. The new parts would not fit the old ones.
- Q: The person has edited the draft since the stop. → A: Their edits stay. A missing part is only written where that track is still empty in these bars; elsewhere it is left out and named. If the sections, tracks, tempo or metre were changed, the command is refused, because the list no longer fits the song.
- Q: The normal `compose` ends with a review that may rewrite passages, also finished ones. Does it run here? → A: Not by itself, because it could change the finished sections. With `--rounds N` it runs, on a draft of its own; the continued song without it stays beside it.
- Q: Where does the result go? → A: To a new draft. The stopped draft and the main version stay as they are.
- Q: The list cannot be stored at the stop (full disk), or the request cannot be stored without loss. → A: The draft stays as today, and the output says that this song cannot be continued, instead of showing a command that would fail later.
- Q: Which other missing parts does the command try? → A: None. A part that was held back because it clashes would clash again; it stays named as missing.
- Q: The song was continued already. → A: Nothing is written; the command names the draft that it made then.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Finish the song from where it stopped (Priority: P1)

A musician lets a long song be written with a time limit. It stops. They listen to what is there, like it, and want the rest, without losing a note.

**Why this priority**: it is the purpose of the feature.

**Independent Test**: a song folder whose compose was stopped at a known part; then the real command.

**Acceptance Scenarios**:

1. **Given** a song of four sections of which 1 and 2 are complete, **When** the command continues it, **Then** the missing parts of 3 and 4 are written, sections 1 and 2 have the same hash as before, and the song is complete.
2. **Given** the same, **Then** the finished song has the same content as one that was written without a stop and without a review.
3. **Given** a new time limit that is reached again, **Then** the command ends as after the first stop, with a shorter list, and can be continued again.
4. **Given** a stop before any section was complete, **When** it is continued, **Then** every part that was written stays and the rest is added.
5. **Given** the song was continued already, **Then** nothing is written and the earlier result is named.

### User Story 2 - Never another song in the same draft (Priority: P1)

The musician repeats the command with another seed or an edited brief, or has updated the program.

**Why this priority**: a song made of two songs would be worse than starting again.

**Independent Test**: one option changed at a time.

**Acceptance Scenarios**:

1. **Given** a stopped song with seed 7, **When** it is continued with `--seed 8`, **Then** the command is refused, names the seed with both values, and nothing is written.
2. **Given** a brief file that was changed since, **Then** the same.
3. **Given** the same options as before, **Then** the song is continued.
4. **Given** the program would now write another song from this request, **Then** the command is refused and says so.

### User Story 3 - My edits stay (Priority: P2)

The musician has changed notes in the stopped draft in the studio before continuing.

**Why this priority**: listening and changing in between is the natural use.

**Independent Test**: a draft with an edit in a finished section, one with notes in a missing part, one with a removed section.

**Acceptance Scenarios**:

1. **Given** a changed melody in section 1, **When** the song is continued, **Then** the change is in the result, note for note.
2. **Given** own notes in a missing part, **Then** this part keeps them, is not filled, and is named.
3. **Given** a section was removed, **Then** the command is refused and nothing is written.

### User Story 4 - A song made with an AI is not continued behind my back (Priority: P2)

A stopped draft whose missing parts would come from an AI.

**Why this priority**: consent and money; no program makes such drafts today, and it must stay safe when one does.

**Independent Test**: the workflow with a scripted stand-in.

**Acceptance Scenarios**:

1. **Given** such a draft, **When** it is continued, **Then** the command is refused, says that sending needs an approval that does not exist yet, and 0 requests are made. The built-in engines do not silently take over.

### Edge Cases

- A draft stopped by an earlier version of the program: it has no stored list. Refused with the reason; the way is to compose again.
- The branch is not a stopped draft (main, another draft, a name that does not exist): refused, nothing written; the stopped drafts of this folder are named.
- Parts that were missing for another reason than the time (held back because of a clash) are not tried again; they stay named as missing, and the song is not called complete.
- The song was locked in the meantime, in the main version or in the draft: the rule of `compose` holds; nothing is written.
- The folder is open in the studio, or the disk is nearly full: as `compose` today.
- The program is ended from outside while it composes: no list is stored, as today; only a stop by the time limit can be continued.
- The song folder was moved, or packed and unpacked: the list travels with it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a time limit stops a compose, the song folder MUST keep, together with the draft: the request, the missing parts, and a fingerprint of the whole planned song. The output MUST show the command that continues it, or say why the song cannot be continued.
- **FR-002**: `compose DIR --continue BRANCH` MUST write the missing parts and no other part.
- **FR-003**: Every note, chord and marking that was in the draft MUST be in the result unchanged; a section that was complete MUST have the same hash.
- **FR-004**: The result MUST be a new draft; the stopped draft and the main version MUST stay as they are.
- **FR-005**: A song that was not edited in between MUST, once continued, have the same content as one that was written without a stop and without a review.
- **FR-006**: If a song option that is given differs from the stored request, or the program would write another song from it, the command MUST be refused, name the difference, and write nothing.
- **FR-007**: A missing part MUST NOT be written where its track already has notes in these bars; it MUST be named as left out. If sections, tracks, tempo or metre of the draft were changed, the command MUST be refused.
- **FR-008**: The review MUST NOT run unless `--rounds` asks for it; the output MUST say that it did not run. With it, the continued song without review MUST stay as a draft of its own.
- **FR-009**: `--time-limit` MUST hold for the continuation as for a compose; a second stop MUST be continuable in the same way.
- **FR-010**: The answer MUST have the form of a compose, and in addition name the parts that were added now and the draft that was continued. The song MUST only be called complete when no part is missing.
- **FR-011**: A draft whose missing parts would come from an AI MUST be refused; nothing is sent, and the built-in engines do not replace the AI.
- **FR-012**: The command MUST NOT contact a provider. Without a time stop, `compose` and `song.compose_draft` MUST store and answer the same as before.
- **FR-013**: A second continuation of the same unchanged draft MUST write nothing and name the first result, as long as that draft exists.

### Requirement, test on the person's way, planted fault

"The command" is the real `midigenesis_ws`. The stop is made with the counting clock of `tests/core_standalone/time_stop_check.cpp` in a song folder on disk, so that it falls on a known part.

| Requirement | Test on the person's way | Planted fault that turns exactly this test red |
|---|---|---|
| FR-001 | `stopKeepsRequestAndList` (the folder is opened again by a new process), `stopPrintsTheNextCommand`, `unsavedListIsSaid` | the list is kept in memory only (today); the line is not printed; the line is printed although nothing was stored |
| FR-002, FR-003 (1.1, AC-1) | `twoOfFourSectionsAreCompleted`: 16 bars each; hashes of sections 1 and 2 before and after | section 2 is made again with another seed |
| FR-003 (1.4) | `stopBeforeAnySectionKeepsAllParts` | the first stage is written again |
| FR-004 | `stoppedDraftAndMainStay` | the result is written onto the stopped draft |
| FR-005 (1.2) | `continuedEqualsUninterrupted` | the order of the missing parts is reversed |
| FR-006 (2.1, 2.2, AC-2) | `otherSeedIsRefused`, `changedBriefIsRefused` | the option is ignored; only the name of the brief file is compared |
| FR-006 (2.3) | `sameOptionsAreAccepted` | every song option is refused |
| FR-006 (2.4) | `otherProgramVersionIsRefused`: a folder whose stored fingerprint belongs to another song | the fingerprint is not compared |
| FR-007 (3.1) | `editInAFinishedSectionStays` | the draft is taken as it was at the stop |
| FR-007 (3.2, 3.3) | `ownNotesInAMissingPartStay`, `removedSectionIsRefused` | the part is written over them; the form is not compared |
| FR-008 | `noReviewUnlessAsked`, `reviewLeavesTheContinuedDraft` | the default of one round is used; the reviewed draft replaces it |
| FR-009 (1.3) | `secondStopIsContinuedToo` | the second list names the parts of the first |
| FR-010 | `answerNamesTheAddedParts`, `clashedPartStaysMissing` | all parts are reported as added; only the time list decides "complete" |
| FR-011 (4.1) | `draftMadeWithAnAiIsRefused`: scripted stand-in, requests counted | the built-in engine writes the parts |
| FR-012 | `composeWithoutStopIsUnchanged`: stored versions and answers against stored ones | the record is written for every compose |
| FR-013 (1.5) | `secondContinueNamesTheFirstResult` | a second draft is written |

### Key Entities

- **Part**: one track over up to 8 bars within one section (MG-1631 calls it a window).
- **Stop record**: request, missing parts, parts missing for other reasons, fingerprint of the planned song, the draft and its hash, how the parts are made (built-in or AI).
- **Section hash**: hash over all notes and chords of the bars of a section in all tracks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a stop with 2 of 4 sections complete, one command completes the song; 0 notes of the finished sections differ.
- **SC-002**: Continued and uninterrupted song have the same hash for a stop in each of the three stages.
- **SC-003**: Each single changed song option leads to a refusal, with 0 new drafts.
- **SC-004**: 0 requests to a provider in all tests of this feature.
- **SC-005**: Each planted fault of the table turns its test red and no other.

## Assumptions

- The built-in engines write the same song from the same request in the same version; the program relies on this today.
- "Hash" in the ledger row means the section hash above; the program has none for a single section today, so the test forms it.
- A time limit counts from the start of each command, not over all of them together.

## Out of scope and neighbours

- **MG-1631** (passed) stored nothing by design; its folder is not edited. The additional line in the output is noted as `amendments/001.md` there when this is built. **MG-1592** (passed) says "no resume is promised" for paused work in general; its sentence is not shown after a time stop and stays.
- Continuing after a cancel, a budget limit or a declined request is not part of this feature; none of these can happen in the offline command.
- `song.compose_draft` has no time limit and a published form; it stays.
- **MG-4354**, **MG-4316**, **MG-4307**, **MG-4409** and **MG-4321** touch other code. MG-4409 repeats a whole song of a batch and asks about money; this feature repeats nothing.
- **For the lead**: whether a person should be able to have a whole song written part by part with an AI, and so also continued with one, is a feature of its own.
- **Public page**: `docs/cli/README.md`, "Composing a song with revision rounds", its table row for `compose` and the exit codes; `docs/guides/ai-composer.md` keeps its pointer to it.
