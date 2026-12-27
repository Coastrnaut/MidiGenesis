# Feature Specification: A resumed AI run asks before it goes on with another model

**Feature Branch**: `feat/mg-4765-resume-same-model`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4765: "A resumed tool loop never goes on with another model silently", with ruling 285 (reversible): a resumed run
uses the model it started with; if that is not available or the person chose another, both are named and the person is asked before
a send; the model is in the run's record.

## What is wrong today

An AI run of the Session tab that stopped half way can be continued with **Resume interrupted run**. The record that the song keeps
for this names the plan, the roles and the limits, but not the model. So the run goes on with whatever model is chosen at that
moment, and nothing says so: a song can be half one model's work and half another's, at another price, without the person knowing.
For a model on this computer the session doesn't even know its name and stores "unreported".

## Clarifications

### Session 2026-12-25

Answered with the recommended default, as CLAUDE.md asks; each one can be reversed.

- Q: May a run whose model isn't available go on offline? → A: No. It isn't resumed; the text names the model and the reason. A run
  that goes on offline would be finished by other means than the person started it with, and could not be resumed any more.
- Q: Which question comes first when several are due? → A: The model, then the known question about answers of an older version that
  may be paid again, then each turn whose answer was lost, then consent, then the question about stored answers that can't be used again (added 2026-12-26). Every later question is then about a known model.
- Q: Does a Yes hold for later resumes? → A: Yes, because the record names the new model as the run's model from then on. A third
  model asks again.
- Q: How is a model named in the question? → A: By its name, followed by the way it is reached: "Claude API" or "local AI" (a model on
  this computer or on the network).
- Q: What if the person says Yes and then refuses the consent question? → A: The run isn't resumed and its record is unchanged, the
  same as when no AI is available.

### Session 2026-12-26

Answered by research's second reading and the lead's rulings 343, 348 and 366.

- Q: May a role that already answered be asked and paid for again because its request has changed since? → A: Not without asking. Before
  anything is sent, one question names these roles and says that it can cost money again; No is the default (ruling 366). This holds
  with the same model too.
- Q: What does a resumed run do when its model gives no answer, because it has no price, isn't offered any more, or a limit is
  reached? → A: It stops at that request and can be resumed. No role is made offline in its place (ruling 348). At a usage limit the
  text says so and names Resume.
- Q: Whose work is a change that comes from an answer given before the resume? → A: That of the model that gave the answer (ruling 343).
- Q: When does a decision about a lost answer count? → A: Once the run really goes on: after consent and after the run's record is
  saved. Until then it stays open.

After research's third reading (rulings 377 and 392):

- Q: Does the question of ruling 366 also cover a request that was sent and has no stored answer? → A: Yes. It may have been charged, so it counts like an
  answered one. A request that the provider itself refused doesn't. A "Retry" that the person chose for it is the answer; there is no second question.
- Q: Does a role get new calls when its request has changed? → A: No. One call limit holds per role and run, over all its requests (ruling 392). When none is
  left, Resume says so and sends nothing.
- Q: What do Enter and Escape choose in "Answer lost"? → A: Cancel. Nothing is decided and nothing is sent.

After research's fourth reading (ruling 412):

- Q: What holds when the settings go from A to B and back to A? → A: Everything that the role sent in this run counts, whichever settings it was sent with. Before a
  new request the person is asked; "Abandon" holds for all settings; the stored answers of A and of B are both used again.
- Q: May a stored answer be used when the run has no calls left? → A: Always. The limit stops new requests only.
- Q: What does a resumed run do with a role that can't go on because of the run's limit, no answer in time, a server fault or a stopped request? → A: It stops at
  that role and names it. This also holds for a request that was sent before the interruption, with unchanged settings: the person chooses Retry or Abandon first.
- Q: Which requests count towards the run's limit at a Resume? → A: Every one that the song's records hold for this run, also those of roles that come later. They are
  counted before each role sends something new, so a run never sends more than its limit.
- Q: What does "Answer lost" offer when the run has no calls left? → A: Abandon and Cancel. It says that the run has no calls left; Retry isn't offered.

Found by this feature's own tests:

- Q: Some roles make two reviews. What happens to the second when the first gets no answer in a resumed run? → A: Nothing. The run stops at that role, so the second
  review isn't sent and the person isn't asked about it.
- Q: The song names a role's requests with tools and without tools differently (MG-4749). Do they count apart? → A: No. They count together, for the role's limit, for
  the run's limit and for the question about asking again.

Found by the outside reader before the join:

- Q: What does Resume do while the plan of another run waits for the person's decision? → A: Nothing. It is refused before any question, and names the waiting run. The
  person approves, rejects or cancels first.
- Q: What does a start that is refused change for a run whose plan waits? → A: Nothing that the run sends with: it keeps its own connection, model and record.

## User Scenarios & Testing

### User Story 1 - Another model is chosen now (Priority: P1)

The person started a run with one model, the studio closed, and another model is chosen in the Models panel now. Resume names both
models and asks before anything is sent.

**Why this priority**: it is the fault itself; it can cost money at a price the person didn't expect.

**Independent Test**: interrupt a run with model A, choose model B, press Resume: a question names A and B, and no request was sent.

**Acceptance Scenarios**:

1. **Given** an interrupted run that started with model A and model B chosen now, **When** the person presses Resume, **Then** a
   question names A and B, and nothing has been sent or changed in the song yet.
2. **Given** that question, **When** the person answers No (or presses Enter or Escape, or closes it), **Then** nothing is sent, the
   run can still be resumed, its record is unchanged, and the text says how to go on with A.
3. **Given** that question, **When** the person answers Yes, **Then** the run goes on with B, no request that was already answered
   is sent again (User Story 4 has the one exception, which is asked first), and the run's record names B as its model and A as the earlier one.
4. **Given** a run that went on with B and was interrupted again, **When** B is still chosen, **Then** Resume asks nothing about the
   model; **When** A is chosen again, **Then** it asks, because the run's model is B now.

---

### User Story 2 - The same model goes on without a question (Priority: P1)

The person resumes with the model the run started with. Nothing new is asked.

**Why this priority**: the ordinary case must stay as it is.

**Independent Test**: interrupt a run with model A, press Resume with A chosen: no question, the run goes on.

**Acceptance Scenarios**:

1. **Given** a run started with A from the Session tab, by Claude or by a model on this computer, **When** it is resumed with A,
   **Then** there is no question about the model.
2. **Given** a run started by the AI song flow, **When** it is resumed from the Session tab with the same model, **Then** there is no
   question about the model, because the flow's model is in the record.
3. **Given** any AI run with a record, **When** the record is read, **Then** it names the model and whether it was Claude or a local
   AI. A model on this computer is no longer called "unreported".

---

### User Story 3 - The model is not there, or the record is older (Priority: P2)

No AI is available when the person presses Resume, or the run was recorded by a version that didn't note the model.

**Why this priority**: both are rarer, and both would otherwise go on without the person knowing.

**Independent Test**: resume with no AI available: refused, with the model's name in the text. Resume an older record: asked once.

**Acceptance Scenarios**:

1. **Given** an interrupted run that started with A and no AI that can be used now, **When** the person presses Resume, **Then** the
   run is not resumed, nothing is sent or made offline in its place, the text names A and the reason, and the run stays resumable.
2. **Given** a record without a model, **When** the person presses Resume with B chosen, **Then** a question says that the record
   doesn't name the model of the start and that B would go on; Yes and No work as in User Story 1.
3. **Given** a run without AI (made offline), **When** it stops, **Then** it is not offered for resuming, as before.

---

### User Story 4 - A stored answer can't be used again (Priority: P1)

The run holds paid answers, but a role's request would be another one now: its tools were switched off, the output limit changed, or
the model that is chosen now can't do what the first one could.

**Why this priority**: the person would pay twice for the same work without knowing.

**Independent Test**: interrupt a run, switch the tools of its roles off, press Resume: a question names the roles, 0 requests sent.

**Acceptance Scenarios**:

1. **Given** an interrupted run with an answered role whose tools are switched off since, and the same model, **When** the person
   presses Resume, **Then** a question names the role and says that asking it again can cost money, and nothing has been sent.
2. **Given** that question, **When** the person answers No (or presses Enter or Escape, or closes it), **Then** nothing is sent, and the
   record and the stored answers are unchanged.
3. **Given** that question, **When** the person answers Yes, **Then** the named roles are asked again, each with only the calls
   that its limit leaves after the earlier ones, and there is no second question about them.
4. **Given** a run whose requests are unchanged, with or without tools, **When** it goes on, also with a free model, **Then** every
   stored answer is used, there is no such question, and the run can be resumed again.
5. **Given** a role whose request was sent and got no answer, and changed settings, **When** the person presses Resume, **Then** the question names the role as
   one without a stored answer whose earlier request may have been charged, and nothing has been sent.
6. **Given** a role that has used all its calls of this run, and changed settings, **When** the person presses Resume, **Then** there is no question, nothing
   is sent, the text names the role and says that its calls are used up, and the run is kept.
7. **Given** a role that was asked with settings A, then with settings B, and settings A again now, **When** the person presses Resume, **Then** stored answers are used,
   and before any new request of the role a question names it; after No nothing has been sent, and after Yes it gets only the calls that are left after A and B.
8. **Given** a role whose request with settings B lost its answer, and settings A again, **When** the person presses Resume, **Then** the question about the lost
   answer comes first; after "Abandon" the role is not asked again with either settings.

---

### User Story 5 - The model gives no answer (Priority: P1)

The run goes on, and the model turns out not to be usable.

**Why this priority**: a run finished offline is not what the person resumed, and it can't be resumed any more.

**Independent Test**: resume while the provider says that the model doesn't exist: one request, then the run stops and stays resumable.

**Acceptance Scenarios**:

1. **Given** a paid model without a price, and no permission to send without one, **When** the person presses Resume, **Then** no
   question is asked, nothing is sent, the text names the model and the missing price, and the record is unchanged.
2. **Given** a resumed run, **When** the provider refuses the model's request, **Then** the run stops there, no role is made offline in
   its place, the text names the model and the reason, and a later Resume asks the same role again.
3. **Given** a resumed run, **When** a request leaves and no answer comes, **Then** the run stops, the text says that the request may
   have been charged, and the next Resume asks the person about it before it is sent again.
4. **Given** a resumed run and a request limit, **When** the limit is reached, **Then** the run stops, the text says that a usage limit
   was reached, that nothing was made offline and to choose Resume interrupted run, and a later Resume sends no answered request again.

5. **Given** a request whose answer was lost, **When** the question about it opens and the person presses Enter or Escape or closes it, **Then** nothing is sent,
   nothing is decided, and the next Resume asks again.
6. **Given** a run whose first part got no answer to a request (no answer in time, a server fault, or stopped by the person) and was then interrupted, and unchanged
   settings, **When** the person presses Resume, **Then** the person is asked about that request before anything is sent. Retry sends it once more; after "Abandon"
   the role is made offline; without a decision nothing is sent.
7. **Given** a resumed run with no calls left and a role whose answers are all stored, **When** the run goes on, **Then** the stored answers are used and nothing is sent.
8. **Given** a resumed run with no calls left and a role that needs another request, **When** the run reaches it, **Then** nothing is sent or made offline, the
   run stops, the text names the role and says that this run has no calls left, and the run is kept.

---

### User Story 6 - The plan of another run waits (Priority: P1)

A run waits for the person's decision about its plan. The person opens another branch, which has an interrupted run, and presses Resume there.

**Why this priority**: the waiting run would go on over the other run's model and consent, or the studio would close by a fault.

**Independent Test**: a plan waits on one branch, Resume on the other, back, Approve: every request goes to the first run's own model.

**Acceptance Scenarios**:

1. **Given** a run whose plan waits on branch A and an interrupted run on branch B, **When** the person presses Resume on B, **Then** Resume is refused before any
   question, consent or request, the text names the waiting run and says what to do first, and both runs' records are unchanged.
2. **Given** that refusal, **When** the person goes back to A and approves or rejects the plan, **Then** the run goes on, every request goes to its own model and
   none to the one chosen for B, and the song's record says that the run goes on before the next request is sent.
3. **Given** a run whose plan waits, **When** a new start is refused because of its settings, or another model is chosen in the Models panel, **Then** the
   waiting run goes on with its own model after the decision.
4. **Given** that refusal, **When** the person cancels the waiting run and presses Resume on B again, **Then** B's run goes on, and the cancelled run sends nothing more.

### Edge Cases

- **The song's file can't be written at Resume**: the run doesn't go on, with a free model either, because the record would still name
  the model before. A run record that can't be read stays as it is when a new run can't be stored.
- **A role that the person gave up** ("Abandon") isn't asked again under a changed request.
- **An answer turns out not to fit only while the run goes on**: the run asks before that role; No stops it there.
- **The same model name from the other kind of provider** (Claude, a model on this computer): another model; it is asked.
- **A turn whose answer was lost**: the question about the model comes first, then the known question about that turn; so a repeat
  can't go to another model unseen.
- **Consent**: a Yes here is no consent to contact a service. The known consent question still comes when the model needs it; when
  the person refuses it, the run is not resumed, nothing is sent, and the record is unchanged.
- **A window that can't ask** (no question can be shown): the run is not resumed; the text names both models.
- **A model without a name**, then or now: it can't be known to be the same one, so it is asked.
- **The settings change while the question is open**: nothing is sent; the text names the model that was agreed to and the one chosen now.
- **The model name changes only in spaces around it**: the same model.

## Requirements

### Functional Requirements

- **FR-001**: The record of a run that uses AI MUST name the model and the kind of provider it started with, before the first
  request is sent. This holds for runs of the Session tab and of the AI song flow.
- **FR-002**: Resume MUST compare the model that would be used now with the run's model. When both the name and the kind are equal,
  nothing about the model is asked. Two models without a name do not count as equal.
- **FR-003**: When they differ or can't be compared, Resume MUST name both and ask, before a request is sent, before the person decides about a lost
  answer or an answer that may be paid again, and before anything in the song changes.
- **FR-004**: No MUST be the default answer and the answer of Enter, Escape and closing. After No nothing is sent, the record and the
  song are unchanged, the run stays resumable, and the text says to choose the run's model and to resume again.
- **FR-005**: After Yes the run MUST go on with the model that was named. When the choice changed since the question, nothing is sent and the text names both. Requests that were answered before MUST NOT be sent again, except for the roles that the person agreed to ask again (FR-013).
- **FR-006**: After Yes the record MUST name the new model as the run's model and keep every earlier one, in the order they worked (A, then B, then A again gives A and B as earlier ones).
- **FR-007**: A run that uses AI MUST NOT go on offline at or after Resume. When the model can't be used (none is set up, its settings
  don't allow it, consent was refused, or it has no price and sending without a price isn't allowed), the run is not resumed and its
  record is unchanged. When the model gives no answer to a request of the resumed run (it isn't offered, a usage limit is reached,
  there is no connection), the run stops at that request. No role is made offline in its place, open roles stay open and the run
  stays resumable. The text names the role, the model and the reason; at a usage limit it says so and names Resume interrupted run.
  A stored failure without an answer counts as no answer: the person is asked, or the run stops at that role and names it.
  When the role has a second review, that one is not sent and not asked about either.
- **FR-008**: A record that names no model MUST lead to the question of FR-003, which says in the place of the first name that the record names none.
- **FR-009**: A local AI (on this computer or on the network) MUST be known to the session by the name in the Models panel, not as "unreported".
- **FR-010**: The question and its answers MUST speak only of this Resume ("This Resume has sent nothing yet"), since the run itself may have sent paid requests before. The question and the comparison MUST send nothing, contact nothing and grant no consent.
- **FR-011**: The record MUST hold only the model's name and the kind of provider: no address, key or account.
- **FR-012**: A change made from an answer that was given before the resume MUST keep the name and the kind of the model that gave it,
  in the list of changes and in its approval. An answer stored without a name is that of the model that the run's record names.
- **FR-013**: Before a resumed run sends anything or changes its record, Resume MUST find the roles that were asked already and whose
  request would be another one now (other tools, output limit, output schema or model abilities). A role counts when it answered, or when its request was sent,
  has no stored answer and was not refused by the provider. If there are any, it MUST name them, those without an answer apart, say whether asking them
  again can cost money, and ask, with Cancel as default. After Cancel nothing is sent and the run stays resumable. This holds also
  when the model is the same.
- **FR-014**: The person's decision about a lost answer, and the end of a stored pause, MUST be stored only after consent, after the
  question of FR-013 and after the run's record was saved, and before the first request.
- **FR-015**: A request that the provider refused MUST NOT count as an answer: the next Resume may send it again. When it isn't known
  whether a request was charged, the person decides before it is sent again.
- **FR-016**: The requests that a run made for a role (without those that the provider refused) MUST count towards the role's call limit and the run's call
  limit, also when the role's request has changed since. The role's limit is the one that its first request was started with. When none is left for a
  changed request, nothing is sent, the text says so without asking first, and the run is kept.
  This holds for every earlier request of the role, whichever settings it was sent with, also when the settings are again as they were. One Retry allows one request
  in the whole run, and Abandon holds for all settings. Requests with tools and without tools count together.
  The run's limit is counted from the records of the whole run, also of roles that come later, before a role sends something new. A run MUST NOT send more
  requests than its limit; when the records can't be read, nothing is sent.
- **FR-017**: The question about a lost answer MUST have Cancel as default, and Enter, Escape and closing MUST choose it. When the run has no calls left, it MUST say so and
  MUST NOT offer Retry.
- **FR-018**: In a resumed run a stored answer MUST be used even when the run's limit of calls or output tokens is reached. A role that would need another request
  MUST then stop the run, which is kept, and be named. When the run has no calls left for roles that would be asked again, Resume says so without a
  question; when fewer calls are left than there are such roles, the question says how many.

- **FR-019**: While a run waits for the person's decision about its plan, on this or another branch, Resume MUST be refused before any question, contact or change to a
  record, and the text MUST name that run. A start that is refused because of its settings MUST leave the waiting run's connection, model and record as they were. A run
  MUST NOT send over the connection of another run. After any refused start or Resume, the run that the session still shows MUST keep its number, its settings (steps, calls,
  genre) and the names of its model in the session's record and texts, also when that run has ended.

### Key Entities

- **Run record**: what the song keeps so that an interrupted run can be resumed. New: the run's model, its kind of provider, and the
  earlier models of the same run.
- **Stored answer**: an answer that the song keeps for a role. New: the name and the kind of the model that gave it.

## Success Criteria

### Measurable Outcomes

- **SC-001**: In every case of another, unknown or missing model, 0 requests are sent before the person has answered.
- **SC-002**: With the same model, 0 questions about the model are asked, for all three ways a run can start (Claude, a model on this
  computer, the AI song flow).
- **SC-003**: After Yes, 0 requests that had an answer are sent again, except for roles that the person agreed to ask again.
- **SC-004**: After any resumed run, the record names every model that worked on it.
- **SC-005**: In every case in which a role that was answered, or may have been charged for, would be asked again, 0 requests are sent before the person has answered.
- **SC-006**: In a resumed run, 0 roles are made offline because the model gave no answer or the run has no calls or output tokens left, unless the person chose Abandon.
- **SC-007**: When the settings go from A to B and back to A, 0 requests are sent before the person has answered, and the role's requests over both never exceed its limit.
- **SC-008**: After a refused Resume or a refused start, 0 requests of a run whose plan waited go to another connection than its own.

## Assumptions

- The person changes the model in the Models panel. The question offers no way to switch back by itself, because that would change
  the person's settings for everything else.
- Two models with the same name and kind at two addresses on this network count as the same; the Models panel already asks when the
  address changes.
- "Go on" after the person's decision on a change is the same run in the same window with the same connection, and asks nothing.
- In a resumed run a stored answer is used even when the run's call limit is reached. A role that would need another request then stops the run, which is kept:
  "Stopped at %1: this run has no calls left. Nothing more was sent and the run is kept."
- A model that answered each time, but didn't finish within the role's own number of turns, gave answers: the role's part is made offline as in a first run, and the
  text names that limit. Only when the run's calls are used up too does the run stop there.
- What a resumed run does at the limit of steps, and the choice to have the remaining parts made offline, are MG-5145's. MG-4765 joins first. MG-5145 joins after it and
  replaces the stop of FR-018 and the last-but-one sentence of FR-016 by a question to the person.
  A first run that reaches a usage limit still finishes offline, as before.
- What the question about a lost answer ("Answer lost") says belongs to MG-4864; its default button is set here (FR-017).
- The run's limit of output tokens is counted from the roles that this Resume has come to. Stored answers of later roles aren't in it yet; MG-5145 counts them from the
  records, as it does with the calls. Until then a resumed run can go past that limit by the output of those later answers.
- A lost answer of earlier settings is also asked about when the settings of now can use stored answers. "Retry" sends nothing then.
- It stands on MG-4749 (what is sent and kept) and MG-4783 (the record's kind of requests), which change the same record.

## Outside this feature

- Offering the run's model by itself or switching the Models panel to it.
- The AI song flow's own plan requests, AI verbs and batches.
