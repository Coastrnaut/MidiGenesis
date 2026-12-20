# Feature Specification: Reference guard for runs (registered Q9 rule, 9a and 9b)

**Feature Branch**: `feat/g-originality-perf`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-2153 (CAP-0521; actor system, artifact originality screen, "guard"; nearest MG-792, MG-687, MG-703).
Ledger AC-1: "Implement the registered Q9 rule: 9a rebuilds the initial state from the brief's fields and fails on any
leftover note or hidden snapshot; 9b scans system text, user turns, tool descriptions, snapshots and tool results for
reference file bytes, note blocks or 16-note runs. References are frozen synthetic material, matched by notes, not
titles. Never called 'original' or clearance." AC-2: "For every run, the initial state is empty and no reference
notes, titles or facts appear in any snapshot, request, system text, tool description or tool result, and the overlap
alarm does not fire." The registered rule is docs/lab/research-review-audit/agents-1210b/q9-q11/q9-rule-v2.md §7 (9a)
and §8 (9b).

## Clarifications

### Session 2026-12-20

- Q: How are the brief's bar count and the initial state's bar count compared? → A: The initial state's bar count is the sum of its section lengths (or 0 without sections); tempo is compared at tick 0 to 0.01 BPM, meter at bar 0, section labels and role names in order (FR-001).
- Q: Which note fields does a JSON note list need for the 16-note test? → A: Objects with integer "pitch" and an integer onset under "start", "tick" or "onset", at any depth; relative onsets are compared in the same units as given, so a reference in ticks matches note lists in ticks (FR-005).
- Q: What overlap alarm threshold does the run guard use? → A: The shipped screen's default (0.35, uncalibrated) unless the caller sets one; the report names the value (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The system proves a run started empty and was never fed reference material (Priority: P1)

Before a run's songs count in a study, the system checks the run's record: the initial state it started from, and
every piece of content the run sent or received (system text, user turns, tool descriptions, song-facts blocks,
snapshots, tool results). Against a frozen list of synthetic references, it reports whether the initial state was
rebuilt from the brief alone (9a) and whether any reference material was injected (9b), each with located findings.

**Why this priority**: it is AC-1, the registered rule itself.

**Independent Test**: planted runs: a clean run passes; a run with one leftover note, a hidden chord snapshot, a
reference's file bytes, a reference note-block id, or 16 consecutive reference notes in a JSON note list each fail with
the named reason and location.

**Acceptance Scenarios**:

1. **Given** an initial state with zero notes and tempo, meter, bar count, sections and roles equal to the brief,
   **When** 9a runs, **Then** it passes.
2. **Given** an initial state with any note, or with a chord or motif snapshot while the note list is empty, **When**
   9a runs, **Then** it fails with `leftover_note` or `hidden_snapshot`.
3. **Given** an initial state whose structure differs from the brief, **When** 9a runs, **Then** it fails with
   `structure_mismatch` naming the field, or `structure_from_reference` when that structure equals a listed reference.
4. **Given** content holding a reference's file bytes (whole, base64 or a long enough part), a reference hash or note
   block hash (whole or a prefix of at least 16 hex digits), or 16 consecutive notes of a reference track (same
   pitches, same relative onsets) in a JSON note list or a snapshot, **When** 9b runs, **Then** it fails naming the
   content's kind and place, the reference label and the reason.
5. **Given** a tool result whose match was reproduced exactly by replaying the logged tool call, **When** 9b runs,
   **Then** the match is reported as `gen_replay_coincidence` and does not fail 9b.
6. **Given** any report, **When** it is read, **Then** it never calls the song or run original and makes no claim of
   clearance; it states only what was checked.

---

### User Story 2 - One run-level verdict covering the initial state, all content and the overlap alarm (Priority: P2)

For every run, the system gives one verdict: the initial state is empty (9a), no reference notes, titles or facts
appear in any snapshot, request, system text, tool description or tool result (9b plus title and fact search), and the
overlap alarm (the shipped originality screen against the same references) does not fire on the final song.

**Why this priority**: it is AC-2, the per-run use of AC-1.

**Independent Test**: a clean planted run passes all three parts; a run naming a reference title or fact in a user turn
fails with `reference_title` or `reference_fact`; a run whose final song copies a reference's line fires the overlap
alarm and fails.

**Acceptance Scenarios**:

1. **Given** a clean planted run, **When** the run guard runs, **Then** 9a, 9b and the overlap alarm all pass and the
   run passes.
2. **Given** a run whose user turn names a reference's title or one of its listed facts, **When** the guard runs,
   **Then** it fails with `reference_title` or `reference_fact` and the place.
3. **Given** a run whose final song carries a reference's melodic line, **When** the guard runs, **Then** the overlap
   alarm fires and the run fails.

### Edge Cases

- No references listed: the guard refuses (nothing to check against) rather than passing.
- Content that is not JSON: byte, hash, title and fact tests still run; note-list tests run only on JSON note arrays
  and snapshots.
- A note list shorter than 16 notes cannot match a 16-note run.
- A reference title shorter than 4 characters is not searched (too common to mean anything); this is reported.
- Drum tracks of a reference are not used for note blocks or 16-note runs (as in the rule's §6 drum exclusion).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 9a MUST rebuild the expected initial state from the brief's structured fields (tempo, meter, bar count,
  section labels, role list) and fail on any note in the initial state (`leftover_note`), any chord or motif snapshot
  (`hidden_snapshot`), and any field that differs from the brief (`structure_mismatch`, or `structure_from_reference`
  when it equals a listed reference's).
- **FR-002**: 9b MUST scan every content item of kinds system_text, user_turn, tool_description, song_facts, snapshot
  and tool_result.
- **FR-003**: 9b MUST fail on a reference's file bytes: the whole file, its base64 text, or any part of at least 96
  contiguous bytes (`reference_bytes`).
- **FR-004**: 9b MUST fail on a reference id: the file sha256 or a track note-block sha256, whole or as a prefix of at
  least 16 hex digits (`reference_hash`); ids are resolved by content hash, never by name.
- **FR-005**: 9b MUST fail on 16 consecutive notes of one non-drum reference track (same pitches, same relative
  onsets) inside any JSON note array or snapshot track (`reference_run`).
- **FR-006**: A tool-result match that the caller marks as reproduced by replaying the logged tool call MUST be
  reported as `gen_replay_coincidence` and MUST NOT fail 9b.
- **FR-007**: The run guard MUST also fail on a reference title (4 or more characters) or listed fact appearing in any
  content (`reference_title`, `reference_fact`, case ignored), and on the overlap alarm: the shipped originality screen
  of the final song against the references with outcome `hit`.
- **FR-008**: Every finding MUST give the check (9a, 9b, overlap), reason, content kind and place, and reference label.
- **FR-009**: Reports MUST NOT use the words "original" or "clearance"; they state only what was checked against which
  listed references.
- **FR-010**: The guard MUST be offline, deterministic and part of the Qt-free core; references in tests are planted
  synthetic material only.

### Key Entities

- **Guard reference**: label, file bytes (optional), song, title, facts; derived file sha256 and per-track note-block
  sha256.
- **Brief shape**: tempo, meter, bar count, section labels, role list.
- **Content item**: kind, place, text, optional snapshot song, replay-confirmed flag.
- **Guard report**: schema, statement, 9a, 9b, overlap alarm, pass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted injection (bytes, base64, part, hash, hash prefix, 16-note run in JSON and in a snapshot,
  title, fact) is caught with its reason and place: 100%.
- **SC-002**: A clean planted run passes with 0 findings.
- **SC-003**: A 15-note copy does not trigger `reference_run`; a 16-note copy does.
- **SC-004**: 0 reports contain "original" or "clearance".

## Assumptions

- Reference songs are frozen synthetic material given by the caller; the guard never reads a sealed or external set.
- The §6 overlap matcher (9c) and the 9d tool screen are separate (registered later); the overlap alarm here is the
  shipped MG-669 screen's outcome.
- MGL text note lists are out of scope for the 16-note test in this feature (JSON note arrays and snapshots only);
  recorded as a follow-up.
