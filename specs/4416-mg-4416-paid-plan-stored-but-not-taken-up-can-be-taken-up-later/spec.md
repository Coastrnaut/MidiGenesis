# Feature Specification: A paid plan that is stored can be taken up later

**Feature Branch**: `spec/next-answers` (specification only; the build gets its own branch)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4416: "When the planner stored the plan but the record of the run failed, --resume refuses. The only way on that it names is --abandon-uncertain, which sends
and pays again, although the valid plan is in the song." Addition of the lead, 2026-12-23: "before a second payment the person is told that a stored paid plan
exists and can take it up."

## Background

`studio song create` asks an AI for the plan of a song. When the plan has arrived, two things are stored one after the other: the plan itself, and the record that
says how far this song is. When the second one fails (a full disk, a locked folder), the plan is in the song, checked and paid for, but the song doesn't know it.

Today (read, not reproduced):

- A rerun with `--resume` is refused with "has a stored answer that this song flow did not take up", and says that "the stored answer cannot be taken up yet"
  (`src/cli/studio/studio_song.cpp:572-585`). MG-4363 names this as its known gap.
- The way on that it names is `--abandon-uncertain`. With it the command sends and pays again at once, without another word (`:586`).
- The command that failed says that the provider's reply "is not stored in the song" (`src/cli/studio/studio_core.cpp:719`, `:735`), although the plan made from it is.
- `studio song status` shows the plan but doesn't say that it waits or how to go on (`studio_song.cpp:1052-1057`).
- The AI song flow of the studio has no such second record: it shows the newest stored plan for review when the song is opened (`src/gui/ai_song_flow.cpp:128-141`). But when
  the stored plan can't be read, it goes to the review all the same and uses a plan that isn't there (`:153-157`), which can end the program.

## Words

- **Stored plan**: a plan by a model that arrived, passed the checks, and is kept in the song.
- **Taken up**: the song's flow has reached the step "plan" with it.
- **Waiting plan**: the newest readable stored plan of this flow that isn't taken up, while the flow has no plan at the step "plan".
- **Damaged**: the plan's text or its parts are missing in this copy of the song, can't be read, or don't match their fingerprint.

## Clarifications

### Session 2026-12-23

Unattended run: each question was answered with the careful default (lead's standing rule); all are reversible.

- Q: Does `--resume` take a waiting plan up by itself, or does it need another word? → A: By itself. `--resume` means "go on", and it sends nothing and costs nothing.
- Q: What does `--abandon-uncertain` do when a plan waits? → A: It is refused before anything is sent. The message says that a paid plan is stored, and names both ways: take it up free, or
  ask for another one and pay again. The word stands for a request whose outcome is unknown; here the outcome is known.
- Q: How does the person ask for another plan all the same? → A: With `--abandon-stored-plan ID`. The ID is the one of the waiting plan, and the message gives it. So nobody
  pays again out of habit, and a script can't say it beforehand.
- Q: What becomes of the first plan then? → A: It stays in the song. While no newer plan is there (the new request was refused, failed, or its outcome is unknown), it goes on waiting, and
  `--resume` takes it up.
- Q: Does the failed command still show the reply? → A: Yes, as MG-4363 says. Only the sentence about it becomes true: the plan made from it is stored, and `--resume` takes it up.
- Q: Does taking up need the provider, the consent, or the budget? → A: No. `--provider` can be left out. When it is given, it isn't asked.
- Q: Is the stored plan checked again with today's list of private names? → A: No, as with every plan that a flow already has. It was checked when it arrived.

- Q: Two stored plans of one flow: which one waits? → A: The newest one that can be read. When a newer one is damaged, the result says so; nothing is dropped silently.
- Q: What does `--abandon-stored-plan ID` do without a provider? → A: The built-in planner makes a new plan, free and named as such, as in every call without a provider.

### Session 2026-12-31 (research's sentences of 2026-12-25, FR-A to FR-G in the ledger, compared when the branch was taken over)

- FR-A (taken up with any `--provider`, or none): FR-001. Nothing to add.
- FR-B: also the brief must be the flow's. A stored plan that was made for another brief is not used (added to FR-003).
- FR-C: the refusal names the request and the check that failed: its text, its parts, or the brief (added to FR-003). A status that this version doesn't know counts as an unknown outcome.
- FR-D: `plan.source` is `model`, `calls` is 0. `plan.reply_count` is the stored number, or `unknown` when it was not stored; it is never 0 (added to FR-002).
- FR-E: when the flow can't note that the plan is used, the error says that nothing was sent, that the plan stays, and that the same `--resume` can be given again (added to FR-001).
- FR-F: one line on standard error before the reservation, also with `--json`. Research wrote it for `--abandon-uncertain`. The lead's option `--abandon-stored-plan ID` (2026-12-23) stays in front of a readable plan, because it is the
  more careful way: `--abandon-uncertain` alone never pays for a second plan while a readable one waits. The line stands before the request of `--abandon-stored-plan ID`, and before that of `--abandon-uncertain` when the stored plan is damaged.
- FR-G: `--dry-run` says that the plan would be taken up; `--plan-prompt` is refused. Nothing else to add.
- The amendment of MG-4363 (its FR-010 and its known gap) is specs/4363-mg-4363-paid-answer-survives/amendments/001.md.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The paid plan is used, not bought again (Priority: P1)

A person's disk was full when the plan arrived. They free some space and run the command again with `--resume`. The song goes on from the plan that they paid for.

**Why this priority**: today the only way on costs a second payment for something that lies in the song.

**Independent Test**: song create with a stand-in provider where the write of the flow record after the plan fails; run again with `--resume`; count the requests and the booked attempts,
and compare the plan with the one that arrived.

**Acceptance Scenarios**:

1. **Given** a waiting plan, **When** the person runs the same command with `--resume`, **Then** 0 requests are made, 0 attempts are booked, the flow goes on from this plan as far as the
   call asks, and the result says that the stored plan was taken up and that nothing was sent.
2. **Given** a waiting plan, **When** the person runs it with `--resume` and no `--provider`, **Then** the same happens, and the plan is still named as made by the model.
3. **Given** a waiting plan whose tempo, metre or key differs from the brief, **When** it is taken up, **Then** the differences are named and decided as in a run without a fault.
4. **Given** the command that failed, **When** the person reads its error, **Then** it says that the plan is stored in the song and that `--resume` takes it up without sending anything.
5. **Given** a waiting plan, **When** the person runs `studio song status`, **Then** it says that a paid plan waits, and how to take it up.

---

### User Story 2 - Nobody pays twice without knowing (Priority: P1)

The person runs the command with `--abandon-uncertain`. Before anything is sent they learn that a paid plan is stored.

**Why this priority**: the lead's addition; the second payment happens at once today.

**Independent Test**: the same song; run with `--abandon-uncertain`, then with the ID; count the requests after each run.

**Acceptance Scenarios**:

1. **Given** a waiting plan, **When** the person runs the command with `--resume --abandon-uncertain`, **Then** it ends with exit code 7, 0 requests are made, nothing in the song changes, and the
   message names the plan's ID, the free way (`--resume` alone) and the paid way (`--abandon-stored-plan ID`).
2. **Given** a waiting plan, **When** the person runs it with `--resume --abandon-stored-plan ID` and a provider, **Then** one new request is made and booked, and the result lists the first plan
   among the abandoned ones.
3. **Given** the same call with another ID, or with no plan waiting, **When** it runs, **Then** it is refused, 0 requests are made, and the message says which plan waits, or that none does.
4. **Given** that new request brought no plan (refused before the send, failed, or its outcome is unknown), **When** the person runs the command with `--resume`, **Then** the first plan is taken
   up, nothing is sent, and the result names what is known of the newer request.

---

### User Story 3 - A damaged or refused plan is never used (Priority: P1)

**Why this priority**: a wrong song from a broken plan is worse than a refusal.

**Independent Test**: a waiting plan whose stored text is removed or changed in the song's store; a plan that the checks refused; run with `--resume`. In the studio: open such a
song and start the AI song flow.

**Acceptance Scenarios**:

1. **Given** a damaged stored plan, **When** the person runs the command with `--resume`, **Then** it is refused with exit code 7, nothing is sent, and the message says that the stored plan can't be read
   and that `--abandon-uncertain` asks and pays again.
2. **Given** a plan that was refused by the checks and whose refusal the flow couldn't record, **When** the person runs it with `--resume`, **Then** the refusal is the one of today, and says that the plan was refused.
3. **Given** a request without any stored answer, **When** the person runs it with `--resume`, **Then** the refusal is the one of today, word for word.
4. **Given** a song whose newest stored plan is damaged, **When** the person opens the AI song flow in the studio, **Then** the flow stands at the step Plan, says that the stored plan can't be read, sends
   nothing, and the program goes on running.

### Edge Cases

- The person repaired a refused plan of this flow in the studio (Show refused plan): it is a stored plan now, so `--resume` takes it up.
- The person approved the waiting plan in the studio's AI song flow: `--resume` takes it up and doesn't approve it a second time.
- `--resume --until brief`: ends at the brief as today and takes nothing up.
- `--dry-run --resume`: shows what taking up would give, and stores nothing.
- The write of the flow record fails again while the plan is taken up: an error as today; the plan goes on waiting, and nothing was sent.
- `--plan-prompt` with a waiting plan: refused as for a flow that already has a plan, because it can't change it.
- A call without `--resume`: refused as today because the flow exists (`studio.song.exists`).
- A song that holds AI notes: the song can't be made there (MG-4378), but the waiting plan can be written to a file: `--resume --until review --plan-out FILE` without `--provider` takes it up and sends nothing.
- A new request was sent with `--abandon-stored-plan`, its plan was stored, and the record failed again: the newer plan waits. When it is damaged, the first one waits, and the result names the damaged one.
- A plan of the built-in planner whose record failed: made again as today; it is free.
- A flow from before this feature: its waiting plan is taken up in the same way.
- An older program opens a song in which a plan was taken up: it sees an ordinary flow at the step "plan".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio song create --resume` MUST take a waiting plan up: the flow reaches the step "plan" with it and goes on as far as the call asks. It MUST send nothing, book nothing, and need neither
  `--provider` nor consent nor budget. The plan, its differences from the brief and its source MUST be the ones that were stored.
- **FR-002**: The result of FR-001 MUST say that a stored plan was taken up (with the ID of its request), and `calls` MUST be 0. One sentence for the person MUST say that nothing was sent.
- **FR-003**: A stored plan MUST be taken up only when its text and its parts are present, readable and match their fingerprints. When the flow has no readable stored plan, a damaged one MUST be refused with exit code 7; the message says what is wrong, that nothing
  was sent, and the ways on.
- **FR-004**: A refused plan and a request without a stored answer MUST be treated as today, with today's words. So MUST a request that failed, when no other plan waits.
- **FR-005**: `--abandon-uncertain` MUST be refused while a plan waits: exit code 7, before any request, record or booking. The message MUST say that a paid plan is stored, give its ID, name `--resume`
  alone as the free way, and name `--abandon-stored-plan ID` as the way that asks and pays again.
- **FR-006**: `--abandon-stored-plan ID` MUST ask for a new plan only when ID is the waiting plan of this flow; otherwise it is refused before any request. Its help text MUST say that a paid plan is given up and that a new one costs again. It MUST obey consent, budget and every other check of a first request.
- **FR-007**: A plan set aside with FR-006 MUST stay in the song and go on waiting until the flow has a newer plan. When it is taken up after a newer request, the result MUST name that request and what is known of it; nothing is resent.
- **FR-008**: When song create fails after the plan was stored, its error MUST say that the plan is stored in the song and that `--resume` takes it up without sending. It MUST NOT say that nothing is stored. The reply is still shown as MG-4363 says.
- **FR-009**: `studio song status` MUST say that a plan waits, with its ID and the way on. A damaged one MUST be named as damaged.
- **FR-010**: The AI song flow in the studio MUST NOT offer a damaged plan for review. It MUST stand at the step Plan, say that the stored plan can't be read and that nothing was sent, and leave asking again to the person.
- **FR-011**: The texts that are sent, the checks of a new plan, and the booking of a request MUST NOT change. No path of this feature MUST send by itself.
- **FR-012**: The command line's page MUST say how a waiting plan is taken up, what `--abandon-uncertain` and `--abandon-stored-plan` do, and MUST NOT say any more that taking up isn't possible.

### Which test shows each requirement as broken

Each planted fault is one change in the program that must turn exactly the named check red. The checks go through the command or the window.

| Requirement | Check | Planted fault |
|---|---|---|
| FR-001, FR-002 | failed record, then `--resume`: 0 requests, 0 attempts, same plan | today's refusal |
| FR-001 | the same without `--provider`: source is the model | the built-in planner makes a new plan |
| FR-003 | the plan's text is missing: refused with the reason | the check for a damaged plan is left out |
| FR-004 | refused plan, unknown outcome: today's words | every stored outcome counts as a waiting plan |
| FR-005 | `--abandon-uncertain`: 0 requests, the message names both ways | today's second request |
| FR-006 | wrong ID: 0 requests | the ID isn't compared |
| FR-007 | the new request is refused by the budget; `--resume` takes the first plan | the first plan is forgotten when the new request is recorded |
| FR-008 | error text of the failed command | today's sentence |
| FR-009 | song status names the waiting plan | the sentence is left out |
| FR-010 | the window with a damaged plan stands at Plan | today's step Review |

### Key Entities

- **Waiting plan**: belongs to one flow; known by the ID of its request; usable or damaged.
- **Flow record**: how far this song is, which request its plan comes from, which requests were abandoned, and (new) which stored plan was set aside.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After a failed record, a person gets from the stored plan to the finished song with 1 more command, 0 more requests and 0 more booked attempts.
- **SC-002**: In 100% of the calls with `--abandon-uncertain` while a plan waits, 0 requests are made and the message names the free way first.
- **SC-003**: For each store write that fails between the arrival of the plan and the end of the command, a rerun with `--resume` sends 0 requests; it takes the plan up whenever the plan was stored.
- **SC-004**: 0 songs are made from a damaged or refused plan, in the command and in the studio.

## Assumptions

- After MG-4363, which holds the reply in memory and refuses the rerun. This feature replaces its "Known gap" and the sentence of its FR-010 about a stored plan; MG-4363's folder isn't changed here. If it has passed by then, the change goes into its
  amendments folder.
- Neighbours: MG-4378 (its check in song create comes first, in the same function), MG-4205 (cut replies: no plan is stored, as today), MG-4260/MG-3939 (one rule for AI answers; the planner's checks aren't changed here).
- The command reaches stand-in and replay providers only today (MG-685). The rule is for the day when it reaches a paid one, and for the studio.
- `--abandon-stored-plan ID` is a new option of the command (a public contract). The lead agreed to it on 2026-12-23.
