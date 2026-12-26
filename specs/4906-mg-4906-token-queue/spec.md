# Feature Specification: The caller that has waited longest gets the next build token (MG-4906)

**Feature Branch**: `tools/token-queue-mg4906`

**Created**: 2026-12-25

**Status**: Draft

**Input**: User description: "Agents run builds and tests through a wrapper that hands out a fixed number of machine-wide tokens. The caller that has waited longest gets the next shared token (first come, first served)."

## Background

Several agents share one computer. Each build and each test run needs a token, and there is a fixed number of them. Until now
there was no order: every waiting caller looked every 15 seconds, and whoever looked first after a token came free got it. A
caller could be passed any number of times. After its time limit (30 minutes by default) it gave up, and a new try had no
advantage from the time already waited.

Measured on 2026-12-25, 18:42 to 22:26 EST, from the record of callers that had to wait:

| Pool | Waits | Gave up | Median | Longest | Total |
|---|---|---|---|---|---|
| build | 17 | 5 | 1,370 s | 2,726 s | 381 min |
| test | 12 | 0 | 312 s | 1,268 s | 89 min |

In 5 of the 17 build waits at least one later caller got a token first, and 3 of those 5 callers gave up. Limit of this number:
some later callers may have used the reserved token, which stays allowed; the record doesn't say which token was taken.

## Clarifications

### Session 2026-12-25

No person was asked. The answers are what the code does, as repaired at 206f9ed506.

- Q: From when do the 10 minutes of a kept place count? → A: From the entry's last sign of life: the moment the caller gave up, or its last look before a kill.
- Q: What if the same folder calls again less than 120 seconds after its call was killed? → A: The new call sees at once that the killed caller is gone and takes its place. For other folders the killed entry counts until the 120 seconds are over.
- Q: Are callers with different limits in one order? → A: No. The order holds among callers of the same pool that were started with the same number of tokens and the same gate share.
- Q: Does the critical-path folder also stand in line? → A: Yes, for the shared tokens. Only the reserved token is outside the line.
- Q: What happens with an entry whose name can't be understood? → A: It is skipped, and each caller that sees it names it once in its output. The line goes on. A person may delete it; nothing waits for that.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Served in the order of arrival (Priority: P1)

An agent that finds every token taken waits in line. When a token comes free, the agent that has waited longest gets it.
Nobody who came later passes it.

**Why this priority**: this is the whole purpose. Without it an agent can wait 45 minutes while others that came later work.

**Independent Test**: one free token and an earlier caller in line; a later caller asks and doesn't get the token.

**Acceptance Scenarios**:

1. **Given** a token is free and an earlier caller with the same pool and limits is waiting, **When** a later caller asks without
   waiting, **Then** it gets no token, ends with exit code 2, and is told how many callers are in line before it.
2. **Given** a token is free and nobody is waiting, **When** a caller asks, **Then** it gets the token at once and leaves no trace.
3. **Given** a caller waits behind another one that no longer counts, **When** a token is free, **Then** the waiting caller gets it.

---

### User Story 2 - A place is not lost by giving up (Priority: P2)

An agent reaches its time limit, or asked without waiting, and calls again a little later. It takes its old place in line, not
the last one.

**Why this priority**: 5 of 17 build waits ended at the time limit. Without this rule they would start behind everybody again.

**Independent Test**: a folder's call ends without a token; the same folder and another folder call again; only the first has the
old place.

**Acceptance Scenarios**:

1. **Given** a call ended with exit code 2 or 3 less than 10 minutes ago, **When** the same folder calls again for the same pool
   and limits, **Then** it has the place of its first call and counts once.
2. **Given** the same, **When** another folder calls, **Then** it gets a new place at the end.
3. **Given** a waiting call was killed and its last sign of life is at most 10 minutes old, **When** the same folder calls again,
   **Then** it has the old place at once, also within the 120 seconds.
4. **Given** a call of a folder is still waiting, **When** the same folder makes a second call, **Then** the first keeps its place
   and the second gets a new one at the end.

---

### User Story 3 - The line never holds the work up (Priority: P1)

A killed caller, a damaged entry or a folder that can't be written must not stop the others. In doubt the wrapper works as it did
before there was a line.

**Why this priority**: all builds and tests of all agents go through this wrapper. A line that blocks would stop all of them.

**Independent Test**: put a dead entry, an entry with an unknown name, and an unusable place for the line in the way, one at a
time; callers still get free tokens and still give up at their limit.

**Acceptance Scenarios**:

1. **Given** an earlier caller has shown no sign of life for more than 120 seconds, **When** a later caller asks and a token is
   free, **Then** it gets the token.
2. **Given** an entry whose name can't be understood, **When** a caller asks, **Then** it skips the entry, names it once in its
   output, and the order of the other entries still holds.
3. **Given** the line can't be used and no token is free, **When** the time limit is reached, **Then** the caller gives up with exit
   code 3, as before.
4. **Given** a place for the line that can't be used, **When** a caller asks, **Then** it goes on without the line and records the
   reason once.
5. **Given** the folder of the critical path and an earlier caller of another folder in line, **When** the reserved token is free,
   **Then** the critical folder gets it past the line, and no other folder does.

### Edge Cases

- **Older copies of the wrapper**: a folder with an older copy has no place in line. It can't hold up a folder with the new copy,
  but it can still take a token out of turn. The line is fully fair only when every folder has the new copy.
- **Several tokens free at once**: callers take them one after the other, each at its next look. A free token can stay unused for
  up to about 15 seconds per caller in line.
- **Called again right after a kill**: the new call from the same folder gets the old place at once. An entry without the mark that
  shows whether its caller still runs (left by the first version of this line, or because the mark couldn't be written) counts for the 120 seconds; until then a new call starts behind it.
- **Different limits**: callers of one pool that were started with other limits are not ordered among each other.
- **Several commands of one folder**: the place belongs to the folder, not to the command. Another command of the same folder can
  use the kept place. Of two that try at the same time, one gets it and the other starts at the end.
- **An entry that can't be renewed** (another program has it open): it keeps its place and the next look tries again. Without a
  renewal for more than 120 seconds it stops counting until one succeeds.
- **An unknown entry stays**: every caller skips it and names it once in its output. It holds nobody up.
- **A quiet stretch**: waiting callers keep their places.
- **The clock is set**: an entry whose sign of life lies in the future is judged by its distance from now, like a past one.
  A jump of more than 10 minutes deletes all entries at the next look: waiting callers make theirs again with their old start,
  and a place kept for a caller that gave up or was killed is lost.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A waiting caller that finds no token MUST take a place in line and keep it while it waits. It looks every 15 seconds,
  and each look is its sign of life.
- **FR-002**: While an earlier caller of the same pool and the same limits waits, a later caller MUST NOT take a shared token. A
  caller that asks without waiting MUST then end at once with exit code 2, and the message MUST say how many are in line before it.
- **FR-003**: A caller that finds a free token and nobody waiting MUST take it at once and leave no trace.
- **FR-004**: A waiting caller without a sign of life for more than 120 seconds MUST NOT count.
- **FR-005**: A caller that ended without a token (exit code 2 or 3) MUST NOT count. A call from the same folder for the same pool and
  limits within 10 minutes of the last sign of life MUST get the old place back. The same MUST hold for a killed caller, at once and
  without the 120 seconds of FR-004. A caller that still runs MUST keep its place against a second call from its folder.
- **FR-006**: An entry without a sign of life for more than 10 minutes MUST be deleted by the next caller that looks.
- **FR-007**: The reserved token of the critical path MUST NOT go through the line. For the shared tokens the critical folder stands
  in line like any other.
- **FR-008**: An entry whose name can't be understood MUST be skipped and named once per call in the caller's output; the line goes
  on. An entry that can't be renewed MUST keep its place, and the next look tries again. Only when no entry can be written MUST the
  caller go on without the line, as before this feature, and write one line with the reason to the record of waits.
- **FR-009**: The time limit of a waiting caller MUST hold in every case, with and without the line.
- **FR-010**: A folder with an older copy of the wrapper MUST NOT hold up a folder with the new copy through the line.
- **FR-011**: Exit codes, the number of tokens, the share during a gate, the quiet stretch, the time limit of the quick pool and the
  refusals MUST stay as they were.

### Key Entities

- **Token**: the right to run one build or one test run. A pool has a fixed number; one of the build tokens is reserved for the
  critical path.
- **Place in line**: one caller's entry: pool and limits, when it first asked, its last sign of life, whether it waits or has
  left, and its folder.
- **Record of waits**: the existing list of callers that had to wait. It gains a kind of line that says a caller went on without
  the line, and why.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a test with a free token and an earlier caller waiting, a later caller gets the token in 0 of the tries.
- **SC-002**: After a kill, the line is free for the next caller within 120 seconds plus one look (15 seconds).
- **SC-003**: In every test with a damaged or unusable line, a caller still gets a free token, and still gives up at its limit.
- **SC-004**: Once every folder has the new copy, the record of an evening shows no waiting caller that a later one passed, apart
  from the reserved token. This is measured after the roll-out, not by a test.
- **SC-005**: The existing tests of the wrapper pass unchanged.

## Assumptions

- The line shares the waiting fairly. It makes no tokens and doesn't shorten the total time waited.
- Nothing is sent over a network, and no product program changes.
- Fewer callers should give up at their limit. That is expected, not promised: it depends on how long the builds take.
- Folders get the new copy when they next take over the main line; until then the limit about older copies holds.
