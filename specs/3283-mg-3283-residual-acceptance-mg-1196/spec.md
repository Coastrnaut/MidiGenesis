# Feature Specification: MG-3283 Loopback critique prints its facts and shows only located findings

**Feature Branch**: `feat/g-engines-7` (spec directory `3283-mg-3283-residual-acceptance-mg-1196`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-3283, residual acceptance on gate-recorded MG-1196 (full review RR22-0021, CX015-0395, CX016-0275,
R-IDEA-30710). AC-1: run critique with LM Studio on loopback: one loopback request, zero non-loopback connections, facts
text printed; a planted run where it does not hold must be rejected. AC-2 and AC-3: each issue cites bar or note, fact and
uncertainty; no unlocated advice. AC-4: the MG-1196 item, once spec only, is covered by test assertions that fail when the
behaviour is planted out.

## Background

MG-1196 (passed at gate 4) released `studio critique facts` and `studio critique s5a`. The second sends one plan and its
measured facts to a local model on a loopback server, once, after consent; the tests core.studio_critique_s5a (in-process
stand-in for the loopback call) and cli.studio_critique_s5a_loopback (the released host against a loopback stand-in
server) prove one request, refusal of non-loopback hosts before any connection and no redirect. Two parts are missing:
the s5a run does not print the facts it sent, and the reply's findings are counted but never checked, so a finding with
no bar, note, fact or uncertainty would be passed on as advice. The S5a system text is frozen by research (core.s5a_reference)
and is not changed; the check is done by MidiGenesis on the reply.

## Clarifications

### Session 2026-12-21

- Q: Does the check change what is sent or the frozen S5a text? → A: No; it reads the reply only, after it is written with its hash (research owns the prompt; a prompt asking for bars and uncertainty is a research ruling, reported as an open point).
- Q: Where does facts_text appear? → A: in every result object the run returns after the facts are measured: the dry run, a success, a provider failure and a reply that is not JSON; a refusal before sending returns only its error.
- Q: What counts as a cited bar in free text? → A: the word "bar" or "bars" (any letter case) followed by optional spaces and a number of at least 1, in the problem or change text.
- Q: Does an AC-1 real LM Studio run belong to this id? → A: No; the loopback request path is proved by cli.studio_critique_s5a_loopback against a loopback stand-in server; a run on the owner's LM Studio is reported as an owner step, not done here.
- Q: What does the check report when the reply object has no `findings` array? → A: nothing to check: accepted_findings 0 and rejected_findings empty; the reply is kept as it is and no warning is added.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The run shows what was measured and sent (Priority: P1)

A musician runs the loopback critique of a plan and sees, in the result, the same fact lines that were sent with the plan.

**Independent Test**: one s5a run through the in-process stand-in; the result's facts text equals the facts lines of the
sent message and the output of `studio critique facts` for the same plan and seed.

**Acceptance Scenarios**:

1. **Given** consent for a loopback server and a plan that compiles, **When** s5a runs, **Then** exactly one request is made
   and the result holds the facts text, equal to `critique facts` output for the same plan and seed.
2. **Given** a non-loopback endpoint with a matching grant (planted), **When** s5a runs, **Then** it is refused with
   studio.provider.not_loopback and zero requests are made (existing behaviour, asserted again here).

### User Story 2 - Only located, grounded findings are presented (Priority: P1)

A musician reads the critic's findings. Only findings that say where (a bar or a note), why (at least one measured fact of
this run) and how sure (an uncertainty) are presented as accepted; every other finding is listed as rejected with the reason.

**Independent Test**: a scripted stand-in reply with one finding of each kind (complete; no location; unknown fact id; no
fact; no uncertainty) gives exactly one accepted finding and four rejected ones with their reasons.

**Acceptance Scenarios**:

1. **Given** a finding citing fact F1 of this run, bar 3 and an uncertainty, **When** the reply is checked, **Then** it is accepted.
2. **Given** a finding without a bar or note, **When** checked, **Then** it is rejected with "no bar or note".
3. **Given** a finding citing F99, which this run did not send, **When** checked, **Then** it is rejected with "unknown fact F99".
4. **Given** a finding with no fact, **When** checked, **Then** it is rejected with "no fact".
5. **Given** a finding with no uncertainty, **When** checked, **Then** it is rejected with "no uncertainty".
6. **Given** a reply with no findings array or an empty one, **When** checked, **Then** zero accepted and zero rejected.

### Edge Cases

- A finding that is not a JSON object is rejected with "not an object".
- A finding may fail several rules; every reason is listed, in the order location, fact, uncertainty.
- A reply that is not one JSON object keeps the existing studio.critique.reply_not_json refusal; no check is made.
- A reply object without a `findings` array (missing, or another type) gives accepted_findings 0 and an empty
  rejected_findings list, with no warning.
- The frozen S5a prompt does not ask for a bar or an uncertainty, so a reply that follows it exactly has its findings
  rejected; the result says so rather than presenting them (a warning names the count of rejected findings and appears only when at least one is rejected; recorded as an
  open point for research).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The s5a result MUST include facts_text: the fact lines sent, exactly as `studio critique facts` prints them for
  the same plan, seed and target length.
- **FR-002**: A finding MUST be accepted only when it (a) cites a bar (an integer field `bar` of at least 1, or the word
  "bar" or "bars" followed by a number in its problem or change text) or a note (a non-empty `note` field), (b) cites at least
  one fact id in `facts` and every cited id is one this run sent, and (c) states an uncertainty (a non-empty `uncertainty`
  text, or a `confidence` number from 0 to 1, both ends included).
- **FR-003**: The s5a result MUST include accepted_findings (the number accepted) and rejected_findings (one entry per other
  finding: its 0-based index and its reasons), whenever the reply is one JSON object.
- **FR-004**: The reasons MUST be from this fixed list: "not an object", "no bar or note", "no fact", "unknown fact <id>",
  "no uncertainty".
- **FR-005**: The check MUST NOT change the reply file, the hashes record, the prompt, the S5a system text or the number of
  requests; it only reads the reply.
- **FR-006**: Everything else of MG-1196 stays as it is: one request, consent first, loopback only, no redirect, no resend.
- **FR-007**: Tests MUST use only the in-process stand-in for the loopback call; no real LM Studio, model or network.

### Key Entities

- **Finding check**: index, accepted, reasons.
- **Facts text**: the S5a fact lines, one per line.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted reply, 1 of 5 findings is accepted and 4 are rejected with exactly their reasons.
- **SC-002**: The facts text in the s5a result equals the facts command's text in 100% of the checked runs.
- **SC-003**: Each assertion fails when its behaviour is planted out (facts text dropped; check skipped; a rule removed).
- **SC-004**: core.s5a_reference and the existing MG-1196 tests pass unchanged.

## Assumptions

- Owner amendment 2026-12-13 allows local loopback providers; this feature adds no provider and no connection.
- A real LM Studio run is not needed for the acceptance: the request path is proved by the existing loopback stand-in server
  test; whether a real Qwen model's findings pass the check is a research question, not an acceptance of this id.
- Dependency: MG-1196 passed.
