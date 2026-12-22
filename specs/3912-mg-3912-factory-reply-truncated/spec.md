# Feature Specification: Factory reply cut off at the output limit (MG-3912)

**Feature Branch**: `feat/factory-reset-and-config-dir` (spec directory `3912-mg-3912-factory-reply-truncated`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3912 (lead brief 2026-12-22): "Factory: a reply cut off at the output limit is held, never counted as
a finished song". Today the factory counts every reply with text as finished. A song that stopped in the middle because
the model reached its output limit then looks like a good song. This matters more now, because the highest effort setting
is about to be used and leaves less room for the song.

## What already exists (MG-3668, MG-3689)

- Every attempt gets a class, a state, a code and a next action. A reply with text is class `ok`, state `replied`; a model
  refusal is `held`; an empty reply is class `malformed`, state `failed`, code `factory.empty_reply`.
- The attempt record already stores the final stop reason. A reply in several turns is joined when the join is clear, else
  the cell is held.
- A held cell is never sent again by `factory run`; only `factory rerun --cell N` makes a new attempt.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision).

- Q: Is a reply of only spaces or line ends a reply with text? → A: Yes for storing it (the bytes are kept), and it is held either way.
- Q: Does a cut-off reply stop or pause the whole run? → A: No. The other songs go on; the held song is shown in the counts and in the list of songs that need a person.
- Q: Which bench state does a cut-off attempt get? → A: `stopped` (started and not finished), so it is never counted as done.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A cut-off song is not taken for a finished one (Priority: P1)

A person runs a batch at high effort. One reply stops in the middle at the output limit. The batch shows that song as held
and says why and what to do; the other songs go on.

**Why this priority**: a half song counted as finished spoils every later step without a sign.

**Independent Test**: a planted stand-in answers with text and stop reason `max_tokens`; the cell is held.

**Acceptance Scenarios**:

1. **Given** a reply with text whose final stop reason is the output limit, **When** it is recorded, **Then** the cell is
   held with code `factory.reply_truncated`, the text and the stop reason are stored, and the next action names
   `factory rerun --cell N`.
2. **Given** a reply without text whose final stop reason is the output limit, **When** it is recorded, **Then** the cell
   is held with the same code and no reply text is stored.
3. **Given** a held cut-off cell, **When** the person runs the batch again, **Then** the cell is not sent; **When** they run
   `factory rerun --cell N`, **Then** exactly one new attempt is made.

### User Story 2 - Finished replies are unchanged (Priority: P1)

**Why this priority**: past and running batches must stay comparable.

**Independent Test**: the existing factory tests pass; a planted reply cut off in its first turn and finished in its second
is accepted.

**Acceptance Scenarios**:

1. **Given** a reply that Claude Code continued in a second turn and whose final stop reason is `end_turn`, **When** it is
   recorded, **Then** it is replied and joined as before.
2. **Given** a reply with stop reason `end_turn`, **When** it is recorded, **Then** its record has the same fields and
   values as before.

### Edge Cases

- The model's context window is full (`model_context_window_exceeded`): the reply is cut off too and is held in the same way.
- Several turns of which the last one is cut off: held; the last turn is stored as the reply, the number of turns is
  recorded and the turns are not joined.
- Claude Code reports an error result instead of a cut-off reply: the class of that error stays as it is today.
- No stop reason reported: as today (read as `end_turn`, marked as inferred in the stream record).
- A cut-off attempt is offered to the song record import: it is refused, because it is not an ok result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reply without a failure whose final stop reason is `max_tokens` or `model_context_window_exceeded` MUST get
  class `truncated`, state `held` and code `factory.reply_truncated`, with or without text. The run MUST go on.
- **FR-002**: The attempt record MUST keep the stop reason. When there is text it MUST be stored as `reply.txt` with its
  sha256 and turn count in the record; without text neither is written. The turns MUST NOT be joined.
- **FR-003**: The next action MUST say that the reply was cut off and name `factory rerun --cell N`. The cell MUST NOT be
  sent again by `factory run`, a resume or an interleave.
- **FR-004**: A cut-off attempt MUST NOT count as delivered in the run's arm envelope, as `done` in its bench part (it is `stopped`), or as an
  ok result in a song record; the import MUST refuse it and say why.
- **FR-005**: Only the final stop reason decides. A reply whose final stop reason is anything else MUST be classed and
  recorded exactly as before.
- **FR-006**: `docs/cli/README.md` MUST name the class, the code and what to do.
- **FR-007**: Tests MUST use the planted stand-in only and cover: cut off with text, cut off without text, continued to
  `end_turn`.

### Key Entities

- **Cut-off attempt**: an attempt with class `truncated`, its stop reason, and its partial text when there is any.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of planted cut-off replies are held; 0 are counted as finished songs.
- **SC-002**: 0 cut-off cells are sent again without `factory rerun`.
- **SC-003**: Every earlier factory test passes unchanged.

## Assumptions

Lead decisions (reversible):

- A cut-off reply without text changes from failed (`factory.empty_reply`) to held, because the reason is known.
- Earlier runs are not re-read: a record written before this feature keeps its class.
- The output limit is part of the approved plan, so a higher limit is a new arm; the feature does not raise it by itself.
