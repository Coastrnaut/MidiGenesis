# Feature Specification: When the record of a paid tool turn's answer fails, it is written once more; the request is never sent again and its use is counted (MG-4708; FR-001..FR-006 moved to MG-4723, the box for a lost answer is MG-5292)

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4708, spec folder `specs/4708-mg-4708-parallel-output-kept`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4708 (reserve, changed by R254 to: HIGH paid output lost, second read 12 of MG-373). Allocation note:
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, 23:46 and 23:48 entries; lead briefs 2026-12-24 (settle cap; reservation
of a request without a limit).


## Scope (narrowed by the lead, 2026-12-25)

MG-4708 keeps exactly one part: **a tool turn whose answer's record fails is recorded once, or the run ends honestly;
the turn is never resent and its use is counted** (User Story 3, FR-007, SC-005).
**Open rest, MG-5292 (ruling 497, 2026-12-28)**: when both writes fail, the answer is lost to the person: its text goes when the run ends.
A box that shows it, with Copy and Save to file, is MG-5292, together with the same place in the AI song flow, where a paid plan can be lost in the
same way. Everything else in this folder moves to MG-4723, widened by the lead, and is kept here only as its record until
MG-4723's own folder exists:

| Moves to MG-4723 | What |
|---|---|
| FR-001, FR-002, SC-001 | a `merged_draft` result is stored as a candidate and named in the reports (User Story 1) |
| FR-003 | the shared batch budget reserves the worst-case output for a request with no output limit |
| FR-004 | settle charges reported usage uncapped and records `overreported_tokens` |
| FR-005 | the workspace budget layer reserves the same worst case |
| FR-006, SC-002..SC-004 | full-song and concurrent window requests always carry an output limit (User Story 2) |

Before this change, a tool turn whose answer could not be recorded ended at once, before its text and its tokens were taken over. The answer existed
nowhere afterwards, and a resume waited for the person, who could pay for the same turn again. A request without tools already kept its answer in
memory. The code behind this is in research.md, "Code facts at af1599c324".

## Background

The background for the moved parts is in MG-4723's spec. For this part: the durable tool loop wrote a turn's answered
record once; when that write failed, the paid answer was dropped and the turn read as interrupted.

## Clarifications

### Session 2026-12-24

These answers concern FR-001..FR-006 and moved with them to MG-4723 (its spec carries them).

### Session 2026-12-25 (narrowed scope)

- Q: When the answer's record fails, is it written again? → A: Once. Before the second write the loop reads whether the
  first write is stored after all, so a turn never has two answered records. Nothing is resent either way (agreed with
  MG-4749's agent, 2026-12-25).
- Q: Which failure code ends the turn when both writes fail? → A: `toolloop.record`, unchanged: the run is told of the loss only
  for this code, and only when both writes failed. MG-4749 then ends the run, so the next role sends nothing.
- Q: Who tells the person? → A: MG-4749's message at the end of the run. It says that the run ended because the answer could not be stored,
  and that this answer is lost. Asking for that answer again is a new request and is paid again; nothing asks again by itself.
- Q: Is the box that shows the lost answer part of this id? → A (ruling 497, 2026-12-28, replacing the judge's answer of 2026-12-26): No. It is
  MG-5292. Its text would say the opposite of MG-4749's "That answer is lost", so the owner has to read both together. Built here: the look
  whether the answer is stored after all, the one second write and the counted use.

## User Scenarios & Testing *(mandatory)*

User Stories 1 and 2 moved to MG-4723 (specs/4723-mg-4723-parallel-output-kept-and-budget/spec.md, lead 2026-12-25).

### User Story 3 - The paid answer of a tool turn whose record fails is kept (Priority: P1) — MG-4708's one part

A role's tool loop sends a turn and the provider answers, but the song folder cannot record the answer. The answer is
paid for, so the loop keeps it and is never charged for it twice.

**Acceptance Scenarios**:

1. **Given** a tool loop whose answer's first record fails and second works, **When** the turn ends, **Then** the answer
   is used, one answered record is stored and no further request is sent for that turn.
2. **Given** a first record that is stored although the store reports a failure, **When** the loop writes again,
   **Then** it reads the stored record back and writes no second answered record.
3. **Given** both writes fail, **When** the turn ends, **Then** the failure is `toolloop.record`, the answer and its
   tokens are kept in memory until this run ends, nothing more is sent, and MG-4749 ends the run.
  Test: `core.role_tool_loop_resume`, the MG-4708 cases.

### Edge Cases

- The song can't be read either after the lost record: nothing is written, the turn stays sent with an unknown answer, and the failure is
  `toolloop.record` (FR-007).
- The program stops between the answer and its record: that is not a failed record. Nothing is written again, and the next resume
  asks the person before anything is sent. The test that imitates such a stop has its own code, `toolloop.interrupted`; no person ever sees it.
- The answer reports no use of its own: it is counted as the budget counts any answer without a report; the second write counts nothing again.
- Every later request of the run: not sent, because the run ends (MG-4749).

The edge cases about budgets and conflicts belong to MG-4723.

## Requirements *(mandatory)*

### Functional Requirements

FR-001..FR-006 moved to MG-4723 (same folder).

- **FR-007** (MG-4708's one part; judge and research 2026-12-26): When the record of a tool turn's paid answer fails,
  the loop MUST read whether it is stored after all. Only when the read says that no answered record exists is the
  answer written once more. When the read fails, nothing is written, the turn stays sent with an unknown answer, and the
  code is `toolloop.record`. When the record fails for good, the run ends with `toolloop.record`, the answer's use is counted once, and nothing is
  sent again. The answer's text is then gone when the run ends; showing it is MG-5292 (ruling 497). A stop of the program between the answer and its
  record is another case: nothing is written again (its test uses the code `toolloop.interrupted`). Given User Story 3,
  When each scenario runs, Then its outcome holds (`core.role_tool_loop_resume`, MG-4708 cases). Planted-fault test: without
  the second write scenario 1 turns red; without the read-back scenario 2 turns red; writing again after a failed read
  turns the StoredThenReadsFail case red; not keeping the answer turns scenario 3 red ("the paid answer is kept in memory").
  Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4708/): plant-tool-turn.md 1 → scenario 1, 2 → scenario 2, 3 → scenario 3 (kept in memory);
  plant-t026-write-after-failed-read.patch → StoredThenReadsFail. The counted use has a test (scenario 3) and no plant.

### Key Entities

- **Answered record**: the stored record that a turn's answer has arrived, with its text and use. A turn has at most one.
- **Lost answer**: a paid answer whose record failed twice. It is counted, but its text goes when the run ends (MG-5292).

The entities of the budget part are MG-4723's.

## Success Criteria *(mandatory)*

### Measurable Outcomes

SC-001..SC-004 moved to MG-4723.

- **SC-005** (MG-4708): In 100% of tested tool turns whose answer's record fails, the turn is sent once, and the answer
  is recorded at most once; when it is not recorded the turn ends with failure `toolloop.record`, is not resent, and its
  use is counted once. (That the person can still read such an answer is MG-5292's criterion.)

## Assumptions

- No change to what is sent, when, or to whom: no new request, no second sending and no change of provider.
- No new text for the person: MG-4749's message at the end of the run stays.
- Overlaps: MG-4749 (ends the run after a lost answer, kept), MG-4723 (budgets and kept conflicts), MG-5292 (shows the lost answer).
- Evidence: the CTest output of the tests named in the FRs (from the part's targeted run and the batch gate's run
  folder) and the planted-fault outcomes recorded in the implementing commit messages.
- No golden song or golden state changes.
