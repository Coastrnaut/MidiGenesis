# Feature Specification: The paid answer of a tool turn whose record fails is recorded once or shown to the person, never resent (MG-4708; FR-001..FR-006 move to MG-4723)

**Feature Branch**: `spec/high-4670-4688` (ledger id MG-4708, spec folder `specs/4708-mg-4708-parallel-output-kept`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4708 (reserve, changed by R254 to: HIGH paid output lost, second read 12 of MG-373). Allocation note:
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md`, 23:46 and 23:48 entries; lead briefs 2026-12-24 (settle cap; no-limit
reservation at `provider_budget.cpp:815`).


## Scope (narrowed by the lead, 2026-12-25)

MG-4708 keeps exactly one part: **a tool turn whose answer's record fails is recorded once, or the run ends honestly;
the turn is never resent; when it can't be stored, its text is shown in the composer window with Copy and Save to
file** (User Story 3, FR-007, SC-005). Everything else in this folder moves to MG-4723, widened by the lead, and is kept here only as its record until
MG-4723's own folder exists:

| Moves to MG-4723 | What |
|---|---|
| FR-001, FR-002, SC-001 | a `merged_draft` result is stored as a candidate and named in the reports (User Story 1) |
| FR-003 | the shared batch budget reserves the worst-case output for a request with no output limit |
| FR-004 | settle charges reported usage uncapped and records `overreported_tokens` |
| FR-005 | the workspace budget layer reserves the same worst case |
| FR-006, SC-002..SC-004 | full-song and concurrent window requests always carry an output limit (User Story 2) |

Facts for the kept part (research recheck at af1599c324): when the record of a tool turn's answer fails, `afterResponse`
returns only a failure (`src/workspace/durable_tool_loop.cpp:356-383`) and `runToolLoop` returns at once
(`src/ai/provider/toolloop.cpp:110-112, 156`), before the text and the tokens are copied (`:163`). The answer exists
nowhere afterwards, and a resume waits for the person, who may pay for the same turn again. The single-request path
keeps its answer in memory (`src/orchestration/durable_role_loops.cpp`, `sendRecorded`); the tool path did not.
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
- Q: Which failure code ends the turn when both writes fail? → A: `toolloop.record`, unchanged:
  `durable_role_loops.cpp` tells the run of the loss only for that code, and MG-4749 then ends the run so the next role
  sends nothing. `replyNotRecorded` is true only when both writes failed.
- Q: Who tells the person? → A: (judge 2026-12-26, replacing the 2026-12-25 answer) MG-4708 shows the answer's text in
  the composer window with the role's name, Copy and Save to file (FR-007, owner wording drafts there); MG-4749's run-end
  summary still says that the run ended because of it.
- Q: Is the box part of this join? → A (2026-12-27, reversible): No. MG-4749's message says "That answer is lost", and the box would
  say the opposite, so the two texts need the owner's yes together. Built now: the read-back, the one second write and the counted
  usage. The box (T028) waits.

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
   tokens are kept in the loop's result for this run, nothing more is sent, and MG-4749 ends the run.

### Edge Cases

- A reply without reported usage: charged the whole reservation, as today; nothing is recorded as overreported.
- A reply that reports more output than the limit pushes the batch's usage past its token budget: the charge stands
  (spend is never under-counted), the next reservation is refused as today, and the excess is visible in
  `overreported_tokens`.
- A model whose fingerprint reports a maximum above 128000: that maximum is used.
- A conflict result whose candidate store fails: the batch fails with the store error (as overlap conflicts do today),
  never reports the job without its candidate.
- Quarantined and failed jobs: unchanged (nothing valid to keep).

## Requirements *(mandatory)*

### Functional Requirements

FR-001..FR-006 moved to MG-4723 (same folder).

- **FR-007** (MG-4708's one part; judge and research 2026-12-26): When the record of a tool turn's paid answer fails,
  the loop MUST read whether it is stored after all. Only when the read says that no answered record exists is the
  answer written once more. When the read fails, nothing is written, the turn stays sent with an unknown answer, and the
  code is `toolloop.record`. When the record fails for good, the answer stays in the turn's result
  (`unrecordedAnswer`). After the owner's yes (T028) the composer window shows it with the role's name under "This answer was paid for but could not be stored in the song. Asking again
  costs again. Copy it or save it to a file before you close the run." (owner wording, draft) with Copy and Save to file
  (as MG-4448: "A copy of the answer is in PATH. The answer itself is still not stored in the song."), until the next
  run starts; the run ends and its usage is counted. Given User Story 3,
  When each scenario runs, Then its outcome holds (`core.role_tool_loop_resume`, MG-4708 cases). Planted-fault test: without
  the second write scenario 1 turns red; without the read-back scenario 2 turns red; writing again after a failed read
  turns the StoredThenReadsFail case red; not counting the usage turns scenario 3 red; not handing the answer on turns
  the "4708 shown" case red (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4708/plant-tool-turn.md).

### Key Entities

- **Kept conflict candidate**: a stored, validated result not in the merged draft; id, kind of conflict, job key.
- **Worst-case output**: the model's output maximum from its capability hints when known, else 128000.
- **Overreported tokens**: reported output above the request's limit; charged (the charge is uncapped) and also counted
  separately so it is visible.

## Success Criteria *(mandatory)*

### Measurable Outcomes

SC-001..SC-004 moved to MG-4723.

- **SC-005** (MG-4708): In 100% of tested tool turns whose answer's record fails, the turn is sent once, and the answer
  is recorded at most once; when it is not recorded the turn ends with failure `toolloop.record`, is not resent, and its
  text is handed to the window once with the role's name.

## Assumptions

- Stored conflict candidates use the existing candidate store and record format (MG-363); no new format.
- `overreported_tokens` is a new machine-readable report field (JSON key); this id adds no new person-visible text
  for it, so no owner wording is needed.
- No change to what is sent, when, or to whom: the feature adds no provider call, no resend and no provider switch; a
  refused reservation sends nothing and is reported, never retried silently on another provider.
- Overlaps: MG-373 (parallel role execution: conflicts kept, FR-004 single writer, FR-007 reported usage, FR-010
  determinism, all kept); MG-363 (candidate store, reused unchanged); MG-485 (workspace provider-budget ledger: its
  reservation changes, its settle and record format do not); MG-3523 (role shares, charged the uncapped figure);
  MG-4314 (`refusalBeforeSend` still runs before any reservation, so a refused request reserves nothing).
- Evidence: the CTest output of the tests named in the FRs (from the part's targeted run and the batch gate's run
  folder) and the planted-fault outcomes recorded in the implementing commit messages.
- Golden reports of full-song runs that include a `merged_draft` window gain a candidate id; the part names these
  golden-state changes before it joins (decision 446).
