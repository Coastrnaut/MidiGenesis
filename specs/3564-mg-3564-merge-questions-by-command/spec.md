# Feature Specification: Every question of the merge window has a command option

**Feature Branch**: `feat/mg-3562-3564-merge`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3564. Each question the window asks during a merge can also be answered by a command option. Acceptance: every merge question of the window has a command option, with one case each.

## What the window asks today

Read from the code at 73240b667 (the studio's "Merge into branch" window).

| Question in the window | Answers | Command option today (`studio branch merge`, `midigenesis_ws merge`) |
|---|---|---|
| Merge from | a branch, version or named version | `--from` |
| Scope | whole song; active track only; bar range (all tracks, with chords and sections) | none: always the whole song |
| From bar, To bar | two bar numbers (from 1) | none |
| Choice for each conflict | keep current, take incoming, take base (default: keep current) | none: a merge with conflicts is refused with exit 7 |
| Merge (button) | write the merge | the store step: `studio branch merge` without `--dry-run` (with `--base-revision`), `midigenesis_ws merge --apply` (with `--base`) |

So a person at the command line can neither merge a part of the song nor answer a single conflict; every merge with a conflict ends in "resolve them in the studio".

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (autonomous run; recorded as lead-decision defaults in the commit).

- Q: Which commands get the options? → A: Both command lines of the studio's merge: `studio branch merge` and `midigenesis_ws merge`. They share one action, so the rules are written once. The MCP tool `song.merge` keeps its present inputs (an assistant is not the person answering the window's questions); its output is unchanged.
- Q: How are the options named? → A: `--track ID` (the window's "active track only": the track number as in the target version), `--bars FROM-TO` (the window's bar range, bars from 1, both included, chords and sections in the range included as in the window), `--answers KEY=CHOICE,...` (one answer per conflict; KEY is the conflict's key from the report, such as `note:42`; CHOICE is `keep_current`, `take_incoming` or `take_base`). `*=CHOICE` answers every conflict not named, as the window's default (keep current) does when the person presses Merge without choosing.
- Q: Can `--track` and `--bars` be used together? → A: No; the window offers one scope at a time. Both together are refused as a usage error, and nothing is written.
- Q: What about a typed value ("Manual value")? → A: The window does not offer it, so the command does not either.
- Q: What does an answer that is not allowed for its conflict do? → A: It is refused with the existing code `ws.merge.resolution` (for example `take_incoming` for a plan or lock question), and nothing is written. Answers to keys that are not conflicts of this merge are refused the same way.
- Q: What does the report show? → A: The conflicts as today, and `answered`: one `KEY=CHOICE` per conflict that was answered. When every conflict is answered, the merge is stored like the window's; when one is left, it is refused with exit 7 as today and nothing is written.
- Q: Do answered merges still need `--accept-semantic` when the merged song has musical clashes? → A: Yes. The answers decide the conflicts; the musical-clash check runs on the answered result as today and still needs its own approval.
- Q: Do the options apply to a promotion (`studio branch promote`, `midigenesis_ws promote`)? → A: No. The window asked about is "Merge into branch"; promotion has its own window and is not changed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Merge a part of the song from the command line (Priority: P1)

A musician wants only the bass of a branch, or only bars 5 to 8, as in the window.

**Why this priority**: today the command line always merges the whole song.

**Independent Test**: two branches that changed two tracks and several bars; merge one track, then a bar range.

**Acceptance Scenarios**:

1. **Given** a branch that changed notes of the bass and the lead, **When** `studio branch merge --branch main --from b --track <bass>` runs, **Then** only the bass changes are taken, as in the window's "Active track only".
2. **Given** a branch that changed notes in bars 2 and 6, **When** `--bars 5-8` is given, **Then** only the change in bar 6 is taken, with chords and sections of bars 5-8, as in the window's bar range.
3. **Given** `--track` and `--bars` together, **When** the command runs, **Then** it is refused as a usage error and nothing is written.

### User Story 2 - Answer the conflicts from the command line (Priority: P1)

**Why this priority**: today every conflict ends the command line merge.

**Independent Test**: a merge with two conflicts; answer each by its key.

**Acceptance Scenarios**:

1. **Given** a merge with conflicts `note:A` and `note:B`, **When** `--answers note:A=take_incoming,note:B=keep_current` is given and the merge is stored, **Then** the merged song has the other version's note A and the current note B, and the report lists both answers.
2. **Given** the same merge, **When** `--answers *=keep_current` is given, **Then** every conflict keeps the current value, as the window does by default.
3. **Given** the same merge, **When** only `note:A` is answered, **Then** the merge is refused with exit 7 and nothing is written.
4. **Given** an answer `take_base` to a key that is not a conflict of this merge, or a choice that is not allowed for that conflict, **When** the command runs, **Then** it is refused with `ws.merge.resolution` and nothing is written.

### User Story 3 - Both command lines agree (Priority: P2)

**Independent Test**: the same answered merge through `midigenesis_ws merge` stores the same song.

**Acceptance Scenarios**:

1. **Given** the merge of story 2, **When** `midigenesis_ws merge DIR --from b --into main --answers ... --base TOKEN --apply` runs, **Then** it stores the same song as `studio branch merge` with the same answers.

### Edge Cases

- `--bars` with the first bar after the last: the two are swapped, as the window does.
- `--bars` with bar 0 or not a number: usage error.
- `--track` with a number that is not a track: the merge has nothing in scope; it reports `ws.merge.nothing` as today when nothing is new.
- `--answers` with one key twice: refused (`ws.merge.resolution`).
- A dry run with answers reports what would be stored and writes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each question of the merge window MUST have a command option in `studio branch merge` and `midigenesis_ws merge`: Merge from (`--from`, existing), Scope "active track only" (`--track ID`), Scope "bar range" with From bar and To bar (`--bars FROM-TO`), Choice per conflict (`--answers KEY=CHOICE,...` with `*`), Merge (the existing store step).
- **FR-002**: `--track` MUST give the same scope as the window's "Active track only" for that track; `--bars` the same as the window's bar range (all tracks, with chords and sections, bars from 1, both included, swapped when reversed).
- **FR-003**: `--track` together with `--bars`, a bar range that is not two whole numbers of at least 1, and an answer text that is not `KEY=CHOICE` items MUST be refused as usage errors, with nothing written.
- **FR-004**: `--answers` MUST resolve each named conflict with its choice and every other conflict with the `*` choice when given; the rules and refusals of the window's resolution apply (`ws.merge.resolution`).
- **FR-005**: A merge whose conflicts are all answered MUST be stored as the window stores it; one with an unanswered conflict MUST be refused with exit 7 as today.
- **FR-006**: The report MUST list the answers given (`answered`, `KEY=CHOICE`, in the conflicts' order).
- **FR-007**: Without the new options, both commands MUST behave exactly as before.
- **FR-008**: The musical-clash approval (`--accept-semantic`) MUST apply to the answered result as it does to an unanswered one.

### Key Entities

- **Answer**: a conflict key and one of the window's three choices.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 window questions have a command option, each with one planted case.
- **SC-002**: An answered merge through the command stores the same song as the same answers through the shared resolution the window uses.
- **SC-003**: 0 files or versions are written by any refused case.

## Assumptions

- Chart commands and the Music lane do not merge workspace versions, so chart MIDI bytes and Music-lane numbers do not move.
- The conflict keys of the report are stable for the same versions (MG-385), so a person can read them from a dry run and answer them in the next run.

## Limits

- No typed values; no questions about song-wide parts (MG-3563 names those).
