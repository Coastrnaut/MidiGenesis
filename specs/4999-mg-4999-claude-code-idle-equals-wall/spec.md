# Feature Specification: MG-4999 a silent Claude Code call is not stopped before its wall limit

**Feature Branch**: `feat/mg-4998-4999-claude-wait`
**Created**: 2026-12-25
**Status**: Draft
**Input**: Ruling 359 (lead, 2026-12-25) and research's sentences for MG-4080 AC-3 (JPEND XII). The studio's Claude Code
route stops a call that writes nothing for 120 s. A healthy answer can be silent longer: the studio allows 8,192 output
tokens, which at the program's own planning figure of 40 tokens a second takes about 205 s, and the command line does
not ask for partial messages, so a long answer can come as one piece at its end. When the call is stopped, the usage is
spent and the answer is lost.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the recommended option, a reversible default.

- Q: Does the idle limit stay a setting of its own? → A: Yes, as a test seam only; the shipped value equals the wall
  limit, and a check asserts the two shipped defaults are equal.
- Q: Is the waiting notice also written to the call record? → A: No; it is shown in the send window only. The record
  (calls.jsonl) is unchanged.
- Q: Which windows show it? → A: The Claude Code send window, which every studio Claude Code send passes through
  (the AI panel's verbs use the same window).

### Session 2026-12-26

Outside judge's four points (judge-fourth/4999.md), recommended answers, reversible:

- Q: What is the waiting sentence word for word? → A: "Claude Code has written nothing for N min since its start. The
  request may have gone out; nothing is sent again by itself. It goes on; press Stop to stop it." (FR-003; owner wording
  list.)
- Q: How is the time written under a minute? → A: "N s" (for example "30 s"); a minute and more is "N min", whole
  minutes. The shipped 300 s always gives "5 min"; "N s" appears only with a test's shorter limit.
- Q: Does waiting longer cost anything? → A: It adds no request; the call that goes on may use more of the allowance, up
  to its answer limit, than one stopped at 120 s would have.
- Q: Which plants cover US2? → A: notice-not-passed, notice-after-end and first-silence-only (FR-008, T009).

### Session 2026-12-31 (taken over onto today's main; replaces the answers above where they differ)

- Q: From when do the 300 s count? → A: From the last output, not only from the start. Claude Code writes its first line at once and may then be silent until its whole answer is there; counted from the start, the sentence would not come in the very case it is
  for. The sentence is therefore without "since its start", and each such silence is said. When output comes, the window says again that it is sending. The factory's own count (MG-4200) is unchanged.
- Q: What if the person has pressed Stop, or the call has ended? → A: Then a silence is no longer said.
- Q: Who reads it aloud? → A: A screen reader hears it once per silence, politely.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A long answer is not thrown away (Priority: P1)

A person sends a request to Claude Code from the studio. The answer takes several minutes and Claude Code writes nothing
until it is done. The studio waits up to the wall limit and shows the answer.

**Why this priority**: today the person pays for the call and gets nothing.

**Independent Test**: a stand-in program that is silent for longer than the old idle limit and then writes a whole
reply; with the limits scaled down, the studio returns that reply, and the stand-in was started once.

**Acceptance Scenarios**:

1. **Given** the shipped settings, **When** the studio's Claude Code route is set up, **Then** its idle limit equals its
   wall limit (600 s).
2. **Given** a call that is silent for longer than the old idle limit and then writes a whole reply before the wall
   limit, **When** it ends, **Then** the reply is the result, and the program was started once.
3. **Given** a call that is still silent at the wall limit, **When** the wall limit passes, **Then** it is stopped and
   recorded as today (code `cli.timeout`, the raw output kept), counted as a call, and never sent again by itself.
4. **Given** a running call, **When** the person presses Stop, **Then** it stops as today.

### User Story 2 - The person knows the studio is still waiting (Priority: P2)

**Why this priority**: with no idle stop, a long silence must not look like a hang.

**Independent Test**: with the notice time scaled down, a silent stand-in makes the send window show the waiting
sentence; the call goes on, and the window's final sentence is as today.

**Acceptance Scenarios**:

1. **Given** a call that has written nothing for 300 s, at its start or after its first lines, **When** that time passes, **Then** the send
   window says that Claude Code has written nothing for that long, that the request may have gone
   out and that nothing is sent again by itself; the call goes on and Stop still works.
2. **Given** output that comes before 300 s, **When** the call ends, **Then** no waiting sentence was shown.

### Edge Cases

- A call that writes a little and then stays silent: it is no longer stopped for the silence; the wall limit still
  holds.
- The notice and the end come together: the window's last sentence is the end's, as today.
- The record of the started command line keeps holding only the hash of the system prompt, never its text.
- Worst case of the longer idle limit and the waiting sentence (lead, 2026-12-26): a call that never writes now holds the
  window until the 600 s wall limit instead of 120 s, so the person waits up to 10 minutes. The sentence appears after
  5 minutes; Stop works at any time before and after it, and nothing is sent again either way. The request was already
  sent when the waiting begins, so waiting longer adds no request; the call that goes on may use more of the allowance,
  up to its answer limit, than one stopped at 120 s would have.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio's Claude Code route MUST use an idle limit equal to its wall limit (shipped: 600 s for both).
- **FR-002**: A call that writes its whole reply before the wall limit MUST give that reply, whatever its silences.
- **FR-003**: After 300 s without any output the send window MUST say so, in exactly this sentence: "Claude Code has written nothing for N min. The request may have gone out; nothing is sent again by itself. It goes on; press Stop to stop it." N is whole
  minutes; under a minute (test limits only) it reads "N s". It is said once for each such silence, stops nothing and starts nothing.
- **FR-004**: A call stopped at the wall limit MUST be recorded as today, with its raw output kept, and MUST NOT be sent
  again by itself.
- **FR-005**: Stop (cancel) MUST work as today.
- **FR-006**: The recorded command line MUST keep the system prompt out (its hash only), as today.
- **FR-007**: No route may send a request again by itself because of this change.
- **FR-008**: Each acceptance scenario MUST have a test and a plant. US1: an idle limit below the wall limit
  (idle-below-wall). US2: the limit not passed to the call (notice-not-passed), the sentence shown after the send has
  ended (notice-after-end), and the time counted from the start only (first-silence-only).

### Key Entities

- **Wall limit**: the longest a call may run (600 s).
- **Idle limit**: the longest a call may write nothing before it is stopped; now equal to the wall limit.
- **Waiting notice**: one sentence after each 300 s of silence.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of tested calls that finish before the wall limit give their reply, with one start each.
- **SC-002**: The waiting sentence appears once in each long silence and never in a call without one.
- **SC-003**: No test shows a second start of the program for one send.

## Assumptions

- The factory route already uses its wall limit as its idle limit (MG-3668) and already tells about silence (MG-4200);
  it is unchanged.
- The experiment cell provider (research's lanes) keeps its lane's own limits; it is out of scope and named for the lead.
- The waiting sentence is visible wording, a default listed for the owner; it reuses the factory's sentence.
- Tests use a stand-in program and made-up replies only; no real `claude`, no provider.
