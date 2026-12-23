# Feature Specification: An output or tool-step limit stop keeps the last verified draft, with its reason (MG-3357)

**Feature Branch**: `feat/spec-ahead-9` (spec ahead; no implementation on this branch)
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-3357, full-review group DRAFT-08a (owner decision 297, group R7-G098): "Output or tool limit keeps
the last verified draft" (CX007-0087, CX015-0174, CX015-0258, CX007-0199; drafts-002.md). CX015-0174 asks to amend
MG-1128 (the plan continuation policy); that amendment is recorded as a note for MG-1128 and is not built here.

## Clarifications

### Session 2026-12-22

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: Which draft is "the last verified draft"? → A: The compose's final draft before any review stage (the report's
  final branch, revision and hash); every window merged into it passed the checks. Review proposals are not changed.
- Q: What happens when the event cannot be stored? → A: The compose returns that workspace error after the drafts are
  saved (they stay on their branches); a report that claims a stored stop is never shown without the stored event.
- Q: Do exit codes change? → A: No. A limit stop is reported, not a new failure; `midigenesis_ws compose` keeps its
  exit codes (a time stop still exits 9).
- Q: How does the history find the record? → A: By the event's subject: each listed revision shows the record of the
  `compose.limit_stop` event whose subject is that revision (the newest one when there are several).

## Background: what exists on main

- The full-song workflow (MG-060 study, `midigenesis_ws compose`, the MCP tool `song.compose_draft`, and the provider
  arms used by experiments) writes a song in stages over draft branches. Each provider window's answer is checked; only
  answers that pass are merged into the stage draft, so every stage draft is a verified, playable song.
- A window whose answer stops at the output limit, or whose tool loop reaches its provider-call limit (the tool-step
  limit), fails; its attempt records the failure code and, since MG-3518, a flag for the tool-step limit. The other
  windows are still merged.
- A time-limit stop (MG-1631) is reported as `time_stop` with the parts left. An output-limit or tool-step-limit stop
  has no such record: the report does not say that the song stopped short for that reason, which draft is the last
  verified one, or which parts were left, and nothing of it is stored in the workspace, so a reopened project cannot
  show it.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | CX007-0087, CX015-0258 | An output-limit stop leaves the last verified draft openable with its reason. | US1 |
| AC-2 | CX007-0199 | A tool-step limit after two kept parts keeps both and lists the unfinished part. | US2 |
| note | CX015-0174 | Amend MG-1128's continuation policy. | Assumptions (not built) |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An output-limit stop is reported and survives reopen (Priority: P1)

A musician runs a compose whose provider stops one part at the output limit. The report says the compose stopped short
at the output limit, names the last verified draft (branch, revision, hash) and lists the part that was left. After
closing and reopening the project, the draft branch's history shows the same stop and reason.

**Independent Test**: the reference study composed with one worker and a mock provider that answers every window with
an accepted draft except the first rhythm-stage window, whose reply stops at the output limit (stop reason max_tokens,
no repair accepted). The report has a `limit_stop` with reason `output_limit` for that window; the final draft opens
(a new workspace service on the same folder) and holds every other window's notes; `midigenesis_ws history DIR
--branch <final> --json` shows `limit_stop` on the final revision.

**Acceptance Scenarios**:

1. **Given** one window stopped at the output limit, **When** the compose ends, **Then** the report's `limit_stop`
   names the last verified draft (the final branch, revision and hash), the number of kept windows and the unfinished
   window with reason `output_limit`.
2. **Given** that run, **When** the project is reopened and the final branch's history is read, **Then** the final
   revision carries the same `limit_stop` record (reason, draft, unfinished windows).
3. **Given** the planted fault "no draft" (the record names no draft or a draft that does not open), **When** the test
   runs, **Then** it fails.

---

### User Story 2 - A tool-step limit keeps the parts already written (Priority: P1)

**Independent Test**: three windows of one track in plan order; a mock provider answers the first two (accepted and
merged) and makes the third reach the tool-step limit. The final draft holds both written windows' notes; the
`limit_stop` lists the third window (section, track, bars, stage) with reason `tool_step_limit`.

**Acceptance Scenarios**:

1. **Given** two kept windows then a tool-step limit, **When** the compose ends, **Then** the notes of both kept
   windows are in the final draft and the third window is listed as unfinished with reason `tool_step_limit`.
2. **Given** the planted fault "edits lost" (the final draft lacks a kept window's notes), **When** the test runs,
   **Then** it fails.

### Edge Cases

- No window stopped at a limit: no `limit_stop` in the report, no event, history unchanged (byte-identical).
- Both a time stop and a limit stop: both records are given; a window left by the time limit is listed in `time_stop`
  only, and a window stopped at a limit in `limit_stop` only.
- A window that stopped at a limit on one attempt and passed on a later repair attempt: it was kept, so it is not
  listed.
- Several windows stopped at limits: all are listed in plan order, each with its own reason.
- No window was kept at all: `last_verified_draft` is the last stage draft there is (at least the plan skeleton) and
  `kept_windows` is 0.
- The review stage after a limit stop runs as before (a limit stop is not a time stop); `last_verified_draft` is the
  compose's final draft before the review (Clarifications), and the review proposals are unchanged.
- The event cannot be stored: the compose returns the workspace error; the drafts stay saved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When at least one window's last attempt ended at the output limit or the tool-step limit, the compose
  report MUST carry `limit_stop` with: `message` (one plain line), `last_verified_draft` {branch, revision, hash} (the
  last merged compose draft), `kept_windows` (merged count), `unfinished` [{section, track, from_bar, to_bar, stage,
  key, reason}] in plan order.
- **FR-002**: `reason` MUST be `output_limit` when the last attempt failed with `provider.max_tokens` or
  `tool.arguments_truncated` at the output limit, and `tool_step_limit` when its tool loop reached the provider-call
  limit (the MG-3518 flag, `tool.loop_limit` or `cli.max_turns`). Other failures (refusal, context window, budget,
  schema) are not listed here; they stay in the run records as today.
- **FR-003**: The same record MUST be stored durably in the workspace as an event `compose.limit_stop` whose subject is
  the final compose revision, in the same run, before the report is returned.
- **FR-004**: `midigenesis_ws history DIR --branch B` MUST show, for a revision with such an event, the record: in JSON
  a `limit_stop` field on that revision entry; in text one line "stopped: <reasons> (<n> unfinished parts); last
  verified draft <hash12>".
- **FR-005**: Without a limit stop, the compose report (CLI and the MCP tool `song.compose_draft`), the workspace
  events and the history output MUST be byte-identical to today's.
- **FR-008**: `midigenesis_ws compose` MUST show a limit stop: in JSON `limit_stop: true` (the record is
  `report.limit_stop`, as for `time_stop`); in text the record's message, then one line per unfinished part
  ("section S, TRACK, bars A-B (STAGE): REASON", S counted from 1 as in the time-stop text). Exit codes are unchanged.
- **FR-006**: The kept windows' notes and the stage drafts MUST NOT change; the record only reports.
- **FR-007**: No automatic resend or continuation follows a limit stop (MG-1128 stays as it is); the record says the
  unfinished parts can be composed again by the person.

### Key Entities

- **Limit stop**: message, last verified draft, kept windows, unfinished windows (with reason).

## Success Criteria *(mandatory)*

- **SC-001**: The output-limit fixture gives the record with reason `output_limit`, and it is read back from a reopened
  workspace.
- **SC-002**: The tool-step fixture keeps both written windows' notes and lists the third.
- **SC-003**: Both planted faults ("no draft", "edits lost") fail the tests.
- **SC-004**: Runs without a limit stop are byte-identical (report, events, history).

## Assumptions

- Mock providers only; no real provider is called by any test.
- CX015-0174 (amend MG-1128) is recorded as an amendment note for MG-1128 by the lead; this feature does not change
  the continuation.
- The LLM song plan of `studio song create` (MG-1128 path) has no draft before its plan is accepted; it is not changed.
