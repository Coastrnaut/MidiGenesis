# Feature Specification: A locked song refuses the AI song request before the planning request is sent

**Feature Branch**: `feat/locks-central`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger entry MG-4043: "The AI song page sends and pays for its planning request before the composer session can refuse over a locked
song." AC-1: with a lock that the session would refuse, no request is sent and no budget is reserved; the message names the lock. AC-2: a
lock set while the planning request runs is still refused before any change, and the plan is kept.

## Background

The AI song page works in five steps: brief, plan, review, generation, approval. Asking for the plan is the first step that costs money.
Since MG-3947 the generation refuses to start when its plan cannot keep what is locked in the open song. That refusal comes two steps too late:
the person has then paid for a plan, and has approved it, which already starts a stored session. This feature asks the same question before
the request, and asks it again before the approval changes anything.

## Clarifications

### Session 2026-12-22

Answered with documented defaults in an autonomous run; each answer is reversible.

- Q: How can the page know that a plan which does not exist yet cannot keep a lock? → A: It tries the plan that the built-in planner makes from the
  same brief. This can be wrong in single cases (a track the AI would have named otherwise); the message therefore says that a plan from this
  brief cannot keep the lock, and names the ways on.
- Q: Is any lock at all a reason to refuse? → A: No. A lock that a plan from this brief keeps (a locked track with a usual name) lets the request
  through, because the session would start too.
- Q: Is the announced repair question sent when a lock was set after the first question? → A: Yes. It belongs to the request that the person
  already pays for, and without it the paid plan is lost.
- Q: Does the refusal clear a plan that was under review? → A: No. Asking for a new plan and being refused leaves the earlier plan in review.
- Q: What comes first, the missing AI connection or the lock? → A: The lock.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No payment for a plan that the song cannot take (Priority: P1)

A person has locked the finished chorus of a song and asks the AI for a plan of a new song in the same song folder. The page says at once
which lock is in the way and what the person can do. Nothing is sent.

**Why this priority**: today the person pays for nothing.

**Independent Test**: lock a section, ask for a plan with a counting stand-in for the AI, and read the message and the count.

**Acceptance Scenarios**:

1. **Given** a song with a locked track that a plan from this brief does not have, **When** the person asks for a plan, **Then** the AI gets zero
   requests, no budget is reserved, no plan request is recorded in the song, and the message names the track.
2. **Given** a locked section, a locked chord, a locked note or a region lock that a plan from this brief would change, **When** the person asks for a
   plan, **Then** the same holds and the message names what is locked.
3. **Given** a refusal of scenario 1 or 2, **When** the person unlocks what the message names and asks again, **Then** exactly one request is sent.
4. **Given** a refusal, **When** the person looks at the page, **Then** the brief is saved, a plan that was there before is still there, and the
   page does not say that the AI connection failed and does not offer the offline planner as a way round the lock.
5. **Given** a song without locks, or with a lock that a plan from this brief keeps, **When** the person asks for a plan, **Then** the request is sent
   as before, with the same bytes.

---

### User Story 2 - A lock set in the meantime (Priority: P1)

While the AI writes the plan, or while the plan waits for its review, the person locks something. When the person approves the plan, the page
refuses before anything changes. The plan stays, and can be approved after the lock is taken away.

**Why this priority**: the plan is paid for; the refusal must not cost it.

**Independent Test**: lock a section while the stand-in AI answers, approve, read the message and compare the stored records; unlock and
approve again.

**Acceptance Scenarios**:

1. **Given** a planning request under way, **When** the person locks a section and the plan arrives, **Then** the plan is stored and shown for review.
2. **Given** scenario 1, **When** the person approves the plan, **Then** the page refuses with the name of the lock; no session is stored or started,
   no request is sent, the plan is not marked as approved, and the song with its locks is unchanged.
3. **Given** scenario 2, **When** the person unlocks the section and approves again, **Then** the same plan starts the generation, without a new
   planning request.
4. **Given** the built-in plan (made offline after an announced fallback), **When** it is approved over such a lock, **Then** the same refusal
   comes.

### Edge Cases

- The brief gives another tempo or metre than the song: then no locked music can be kept, and the request is refused with the list of what is locked.
- The locks of the song cannot be read: refused, because nobody can say what is protected.
- The built-in planner cannot make a plan from this brief: the page cannot tell in advance, and the request goes out as today. The check before the
  approval still holds.
- The AI's plan lacks a locked track although a plan from this brief has it: the request is paid, the approval refuses, the plan is kept. The page
  cannot know this in advance.
- The first answer is not valid and the page asks once more (the announced repair): that question belongs to the request under way and is asked
  also when a lock was set meanwhile, so that the paid plan becomes usable.
- No AI is connected and the song is locked: the lock is named first, since asking again after connecting would be refused.
- A classic song (no song folder): the page works only with a song folder and says so, as today; nothing is sent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before the AI is asked for a plan, the page MUST check whether a plan made from the saved brief can keep the locks of the open song, with
  the same rule and the same compile that decide when a session starts.
- **FR-002**: When it cannot, no request MUST be sent, recorded or paid, no budget reserved and no consent asked. The message MUST name the lock and
  the ways on.
- **FR-003**: This refusal MUST NOT be presented as a failed AI connection, and MUST keep the saved brief and an earlier plan.
- **FR-004**: Before a reviewed plan is approved, the page MUST check that very plan, with the rule of FR-001, against the locks of the song as they
  are at that moment, before a session or an approval is stored.
- **FR-005**: After such a refusal the plan MUST stay in review with the person's choices, and be approvable once the lock is gone.
- **FR-006**: For a song without locks, requests and records MUST be byte for byte those of before.
- **FR-007**: The check MUST never contact an AI.

### Key Entities

- **Lock**: a mark on a track, section, chord, note or region of a song that keeps its music from being changed.
- **Stand-in plan**: the plan that the built-in planner makes from the brief. It is only looked at, never stored or shown.
- **Attempt**: one stored plan request with its answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 5 of 5 kinds of lock (track, section, chord, note, region) that a new plan cannot keep, 0 requests are sent, 0 are recorded and 0
  budget is reserved, and the message names the lock.
- **SC-002**: A lock set during the request leads to 0 new sessions and 0 changed songs, and the plan can still be approved after unlocking with 0
  further planning requests.
- **SC-003**: Without locks, the request has the same bytes as before.
- **SC-004**: A check that runs only after the planning request makes the tests of SC-001 fail.
- **SC-005**: Leaving out the check before the approval makes the tests of SC-002 fail.

## Assumptions

- MG-3947 is in the same batch; its compile over the locks and its messages are used here.
- The built-in planner costs nothing and takes no noticeable time.
- The brief's tempo and metre are what the approval uses unless the person chooses the plan's value, so they are right for the check.

## Out of Scope

- Telling the AI in the planning request what is locked.
- Offering the plan of the open song after a refusal (MG-4045).
- The AI verbs panel, the brief editor and the batch view.
- The song command of the command line: it takes only stand-ins and recorded answers, so it never pays for a plan.
