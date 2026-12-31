# Feature Specification: MG-2871 Truncation diagnosis and delivery outcomes per role (capability MG-1141)

**Feature Branch**: `feat/r7-g008-privacy` (spec directory `2871-mg-2871-cap-mg-1141-pcps`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2871 groups seven asks under MG-1141 (truncated role answers, no silent offline fallback).
This id delivers the stand-alone part: one diagnosis per role reply, a batch report, the delivery outcomes, the clipped-reply
cause, the fallback supply record and separate stage lines. Wiring into the run records, the window display, brief and seed
history, section planning, the audible comparison and replay identity capture are splits."

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: When is a clipped reply counted as reasoning exhaustion? → A: When it stopped at the output limit, its visible answer is
  empty and reasoning tokens are at least 90% of its output tokens; the status is then `no_answer` and the cause
  `reasoning_exhausted` (status and cause are separate fields).
- Q: What is the interrupted material of a reply that was not cut off? → A: `none`; the material is named only for a reply
  that stopped at the output limit.
- Q: How is the reasoning share rounded? → A: Down to a whole percent (3900 of 4096 is 95%).
- Q: What does one stage line look like? → A: `<stage>: model <id or unknown>, <n> tokens` (or `tokens not reported`), with the
  stage names `no_answer_truncation`, `repair`, `model_accepted_plan`, `offline_fallback`, `stored_result`.

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: Which replies can have the cause "music that does not validate"? → A: A complete reply only. A clipped reply also says whether the model spent its room on reasoning; a complete reply whose music does not validate says that (US1).

### Session 2026-12-30

The answers are the sentences of research's outside read of 2026-12-25 (ledger notes, group MM).

- Q: What is an HTTP 200 reply with an empty visible answer and no tool call? → A: `no_answer` with 0 notes, whatever its stop reason.
- Q: And a refusal, and a reply cut by the context window? → A: A refusal is `no_answer` with cause `refusal`. The other counts as cut off, with cause `context_exhausted`.
- Q: What does a reply that is not HTTP 200 give? → A: `no_answer`, material `none` and cause `provider_error`.
- Q: When is a reply that ended normally `delivered`? → A: When it has visible text or a tool call, whatever its length.
- Q: When is cut-off material `unknown`? → A: When the caller didn't name it; it is never guessed.
- Q (writer's default): What is a cut-off reply without visible text but with a tool call? → A: `delivered_partial`; recoverable notes are yes only when notes still parse.
- Q (writer's default): An empty reply with a candidate count of 0? → A: `no_answer`; an empty reply holds no array.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each role reply gets one plain diagnosis (Priority: P1)

A person (or a researcher reading a run record) wants to know, for each role, what the model actually delivered: the whole
answer, part of it, nothing, or no usable candidate, and what was cut off (the plan, a tool call of a role, or a role's
answer). A clipped reply also says whether the model spent its room on reasoning; a complete reply whose music does not validate
says that.

**Why this priority**: today a truncated answer and an invalid answer look the same, so people retry the wrong thing.

**Independent Test**: synthetic role replies give the expected status, material, cause and recovered-note counts; planted
diagnoses that merge the cases are rejected.

**Acceptance Scenarios**:

1. **Given** an HTTP 200 reply that stopped at the output limit and reports usage, with notes that still parse, **When** it is
   diagnosed, **Then** the status is `delivered_partial` and "recoverable notes" is yes; with no parseable notes it is no.
2. **Given** a reply that stopped at the output limit with an empty answer, **When** it is diagnosed, **Then** the status is
   `no_answer` and the recovered notes are 0.
3. **Given** a reply with an empty candidate array, **When** it is diagnosed, **Then** the status is `no_viable_candidate`.
4. **Given** a clipped reply whose output was nearly all reasoning and no visible answer, **When** it is diagnosed, **Then** the
   cause is `reasoning_exhausted`; **given** a complete reply with music that fails validation, **Then** the cause is
   `invalid_music`.
5. **Given** a truncated reply, **When** it is diagnosed, **Then** the interrupted material is named: `plan`,
   `role_tool_call` or `role_answer`, or `unknown` when it wasn't given.
6. **Given** a reply that ended normally with 0 characters and no tool call, **When** it is diagnosed, **Then** the status is `no_answer` with 0 notes; with a tool call it is `delivered`.
7. **Given** a refusal, **Then** the status is `no_answer` and the cause `refusal`; **given** a reply cut by the context window, **Then** it is treated as cut off with cause `context_exhausted`.
8. **Given** an answer that is not HTTP 200, **Then** the status is `no_answer`, the material `none` and the cause `provider_error`.

### User Story 2 - A batch says which briefs never got a plan (Priority: P1)

Over a batch of 30 briefs, 7 have no plan that passed routing. The report must say `no_candidate` for those 7 and give
per-role stop reasons only for the role assignments the run actually reached, never invented ones for briefs that stopped
earlier.

**Independent Test**: a planted batch of 30 with 7 briefs without a route-ok plan reports exactly 7 `no_candidate` and no
role reasons for them.

**Acceptance Scenarios**:

1. **Given** 30 briefs where 7 have no route-ok plan, **When** the batch report is built, **Then** those 7 are `no_candidate`
   with no role entries, and the other 23 list a stop reason for each reached assignment only.
2. **Given** a resumed project whose replies repeat a request lineage, **When** the lineages are counted, **Then** each lineage
   counts once.

### User Story 3 - Fallback and stage lines say what really happened (Priority: P2)

When the offline fallback steps in, the record says whether it supplied notes (the actual melody or part) or only
commentary, which provider identity is known (model named or not, and its limits), and whether the material came from the
pinned local build. The person sees separate lines for: no-answer truncation, repair, the model-accepted plan, the offline
fallback and the stored or committed result, each with the known model and the actual use, plus the share of output tokens
spent on reasoning against the reported limit.

**Independent Test**: synthetic run facts give the five stage lines in that order with model and use, and the reasoning
share; a planted merged line ("completed") is rejected.

**Acceptance Scenarios**:

1. **Given** a role that fell back offline and supplied notes, **When** the fallback record is built, **Then** it says `notes`,
   source `pinned_local_build`, and the remote model identity as known or `unknown`.
2. **Given** a fallback that only added commentary, **Then** it says `commentary_only`.
3. **Given** run facts with a truncation, a repair, an accepted plan, a fallback and a committed result, **When** the stage
   lines are built, **Then** there are five separate lines in that order, each with the model (or `unknown`) and the tokens used.
4. **Given** 3,900 reasoning tokens of 4,096 output tokens and a reported limit of 4,096, **Then** the share line reads
   `reasoning 3900 of 4096 output tokens (95%), limit 4096`.

### Edge Cases

- A reply with no usage reported: status still set; use shown as `not reported`, never 0.
- A reply that ended normally and has visible text or a tool call is `delivered`, whatever its length.
- A reasoning share with 0 output tokens is `not reported`.
- Stage lines for stages that did not happen are left out, never shown as done.
- No reply text, key or account detail appears in any diagnosis or line (counts and codes only).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One diagnosis per role reply MUST give: status (`delivered` | `delivered_partial` | `no_answer` |
  `no_viable_candidate`), interrupted material (`plan` | `role_tool_call` | `role_answer` | `unknown` | `none`), cause (`none` |
  `output_limit` | `reasoning_exhausted` | `context_exhausted` | `invalid_music` | `refusal` | `provider_error`), recoverable notes (yes/no) and recovered note count.
  The list has one more name that this diagnosis never gives: `uncertain`. MG-4907 writes it on the log line of a request that was on
  its way when nobody knows whether it arrived (ruling 589); the status there is `unknown`. Such a request is no reply and stands in no batch report.
- **FR-002**: An HTTP 200 output-limit reply with usage and parseable notes MUST be `delivered_partial` with recoverable yes;
  without parseable notes, `delivered_partial` with recoverable no when it has visible text, and `no_answer` with 0 notes when
  the answer is empty. An HTTP 200 reply with an empty visible answer and no tool call is `no_answer` with 0 notes, whatever its stop reason. A refusal is `no_answer` with cause `refusal`. A reply cut by the context
  window is treated as cut off, with cause `context_exhausted`. A reply that is not HTTP 200 is `no_answer` with material `none` and cause `provider_error`.
- **FR-003**: An empty candidate array MUST give `no_viable_candidate`.
- **FR-004**: A clipped reply MUST be `reasoning_exhausted` when reasoning tokens are at least 90% of the output tokens and the
  visible answer is empty; a complete reply whose music fails validation MUST be `invalid_music`; otherwise an output-limit
  reply is `output_limit`.
- **FR-005**: The batch report MUST give `no_candidate` for each brief without a route-ok plan, with no role entries, and stop
  reasons only for reached assignments; counts per status MUST be totalled.
- **FR-006**: Request lineages MUST be counted once each, whatever the number of replies sharing a lineage id.
- **FR-007**: The fallback record MUST give supply (`notes` | `commentary_only` | `none`), source (`pinned_local_build` |
  `remote`), the remote model identity (`unknown` when not named) and its reported limits (`not reported` when absent).
- **FR-008**: Stage lines MUST be separate, in the order no-answer truncation, repair, model-accepted plan, offline fallback,
  stored/committed result, include only stages that happened, and each name the model (or `unknown`) and tokens used (or `not
  reported`); a reasoning share line MUST follow the clarified wording.
- **FR-009**: CTests `backlog.mg2871.ac01` (US1: FR-001..FR-004), `backlog.mg2871.ac02` (US2: FR-005, FR-006) and
  `backlog.mg2871.ac03` (US3: FR-007, FR-008) MUST each reject planted diagnoses: a truncated reply reported as delivered, an
  empty answer counted with notes, reasoning exhaustion reported as invalid music, a normally ended reply with 0 characters reported as delivered, a refusal reported as an answer, a provider error without its
  cause (ac01); role reasons for unreached briefs and a
  lineage counted twice (ac02); commentary reported as notes and the stages merged into one line (ac03).

### Key Entities

- **Role reply facts**: role, material, HTTP status, stop reason, usage reported, output/reasoning tokens, visible answer
  length, candidate count (or not a candidate reply), parseable notes, music valid, lineage id.
- **Role diagnosis**: status, material, cause, recoverable, recovered notes.
- **Brief outcome**: brief id, route-ok plan (the caller's yes/no: a plan passed routing for this brief), reached
  assignments (the roles whose turn came, so a reply was recorded) with their diagnoses.
- **Fallback record**: role, supply, source, model identity, limits.
- **Stage line**: stage, model, tokens used.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 status kinds and 7 of 7 causes that the diagnosis gives (with `none`, without `uncertain`) are told apart on the synthetic replies.
- **SC-002**: In the planted batch, exactly 7 of 30 briefs are `no_candidate` and 0 role reasons appear for them.
- **SC-003**: A resumed project with 5 replies over 3 lineages counts 3.
- **SC-004**: Every planted wrong diagnosis is rejected (100%); the wrong counter goes through the same check as the right one.

## Assumptions

- Way in: MG-4907. A person runs the diagnosis on the records of a run. MG-2871 isn't recorded as done before it.
- Splits (not delivered here), each larger than this id:
  - writing these records into the aisong and real_validation run records and result.json: MG-4907;
  - provider identity for each replay: MG-3866 (its AC-2 and AC-3), which records it for each call; the replay reads it there;
  - no id yet, proposed to the lead on 2026-12-31: the stage lines in the window; brief and seed history with draft variants; planning by section or role with the person's control and separate caps; the audible comparison at a fixed input room.
- Library with one caller: MG-4907 (`midigenesis replies` and the result files of the research runs) calls the diagnosis, the batch report and the count of requests
  (FR-001 to FR-006). FR-007 and FR-008 (fallback record, stage lines, share of reasoning) have no caller yet; that part waits for an id of its own. The ledger's acceptance text is research's replacement of 2026-12-25 (AC-1: FR-001 to FR-004; AC-2: FR-005, FR-006; AC-3: FR-007, FR-008).
- MG-1366 uses the same words for an empty answer.
- Inputs are synthetic facts; no reply text is read or stored.
- The 90% reasoning threshold is a lead-agent default, reversible, recorded in the clarifications.
