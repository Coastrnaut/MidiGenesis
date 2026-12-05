# Feature Specification: Specialist roles in the AI song flow

**Feature Branch**: `614-mg-614-specialist-roles-in-the-ai-song-flow` (spec directory; work happens on the warm slot branch `feat/mg-614-specialist-roles`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Round 5 plan entry MG-614 (docs/round5/round5-plan.md, acceptance as corrected on main in 149f07e4): "Add the
melody, bass, rhythm/percussion, orchestrator and form/genre roles to the coordinator's runnable roles and stage them per
track in the AI song flow, each with its MG-611 tool set, sharing the generation call budget fairly (research EP-1).
Acceptance: A mocked-provider AI song run invokes each specialist role for its track with tool access and the guard
facts, stays within the generation call budget, reaches the plan's full length within 10% and stages its output as
proposals, recording how many proposals each role staged; the six coordinator roles still run; no benefit is claimed."

## Context

The AI song flow (MG-592) turns an approved plan into a song by running a coordinator session over the compiled plan.
That session runs only the analysis and review roles (harmonic analyst, rhythmic analyst, mix/texture reviewer, music
theorist, transition specialist, independent critic, then the offline revision specialist and the reviewer). The roles
that actually write parts - melody, bass, rhythm, orchestration and form - exist with their MG-611 tool sets but never
run in the flow. The MG-607 real runs (`.autonomy/evidence/MG-607/real-*-aisong`) and research pilot P1
(docs/lab/p1/RESULTS.md) show the consequence: the role stage used 9 to 22 provider calls on six roles, the critics
staged no proposals in one Claude run, and nobody touched the missing bass, the unregistered leads or the looping hook.
Research proposal EP-1 (docs/lab/engineering-plan.md) asks for the generation specialists to run per track, like the
MG-375 full-song workflow's per-track windows.

This feature runs the five generation specialists in the AI song flow, each on its own track, with its tool set and the
measured guard facts of that track, inside the same 32-call generation budget shared fairly between all provider roles.
Everything they produce is a proposal the person approves or rejects. No quality benefit is claimed: whether these roles
improve songs is for a later real run and the owner's blind listening.

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: Which role profiles fill the "rhythm/percussion" and "form/genre" slots? → A: The roles the task plan already
  assigns to those task kinds (`roleForTaskKind`): rhythm kind -> `rhythm_specialist`, form kind -> `form_specialist`.
  `percussion_specialist` and `genre_specialist` stay directly callable and are not added (one role per slot keeps the
  step and call budget inside its limits and the adopted session already has tasks for exactly these five roles).
- Q: Do other coordinator sessions (Composer Session panel, CLI, MCP, tests) change? → A: No. The specialists become
  runnable (a session may list them) but the default session keeps its current roles; only the AI song flow asks for
  the default roles plus the five specialists. Existing session logs and fixtures stay unchanged.
- Q: In which stage do the specialists run? → A: The proposal stage, after the music theorist and before the transition
  specialist, in the order form, melody, bass, rhythm, orchestrator (the task plan's prerequisite order). The review merge
  stays first-wins by stage and submission order.
- Q: What are "the guard facts"? → A: Measured numbers of the role's track on the session's version of the song, labelled
  as guards and not quality judgements: note count, lowest/highest pitch and range, stepwise share and interval entropy
  of the line, strong-beat chord-tone share (pitched tracks with chords), register overlap with the other pitched
  tracks, bars the track covers, and the song and plan length in bars. They are sent in the role's request and written to
  the run log.
- Q: What does a specialist stage? → A: Its native candidate for its track and one plan section (bass lines, rhythms,
  orchestration, melody theme revision or phrase, form development), as a lock-checked proposal, plus any change it
  proposes through its propose tool. When the native specialist finds no candidate, a deterministic regeneration of the
  same window is proposed instead, so every role with an unlocked track has output for the person to judge.
- Q: Which track does each specialist get? → A: Assigned deterministically from track roles: melody -> the first lead
  track (else the highest pitched non-bass, non-drum track); bass -> the first bass track; rhythm -> the first drum
  track; orchestrator -> the first remaining pitched track; form -> the last section of the next remaining pitched
  track that plays in two or more sections (else the melody track's last section, a different section from the melody
  specialist's), developed from that track's first section. A role with no track records a note and runs its analysis
  only. (Revised during implementation: a THEME revision by the melody specialist touches every section of its track,
  so form on the melody track would conflict; a free track keeps the windows disjoint.)
- Q: How are staged counts recorded? → A: Per role in the session report and in a run-log line, and the flow's final
  status names them.

### Session 2026-12-02 (clarify pass)

- Q: What happens when a specialist's model answer is unusable (invalid JSON, refusal, timeout)? → A: The role keeps its
  native candidate, records the fallback reason in its provenance and the run log (as every MG-203 role does) and the
  run continues; nothing is resent automatically.
- Q: Is anything new persisted? → A: Only the role list in the durable resume record (so a resumed run runs the same
  roles); staged proposals, run log and report are persisted by the existing composer-session save. No new store, no
  schema version change; an old resume record without a role list resumes with the default roles.
- Q: How is the acceptance demonstrated? → A: A Qt-free core check (mocked tool-capable provider, compiled four-track
  multi-section plan, coordinator with the AI song roles and a 32-call budget) proves FR-001..FR-009 and SC-001..SC-005;
  the GUI AI song flow test proves the flow asks for the specialist roles, persists them and names the staged counts.
  Real-provider runs are out of scope (no owner cap); no owner blocker exists for this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The generation specialists write their parts in the AI song flow (Priority: P1)

A person approves an AI plan; the generation runs the analysts as before and, in addition, the form, melody, bass,
rhythm and orchestration specialists, each on its own track, each with its musical tools and the guard facts of its
track. Their parts appear as changes waiting for approval in the Session tab.

**Why this priority**: This is the research finding EP-1: the roles that can fix a missing bass or a looping lead never
run.

**Independent Test**: A mocked-provider AI song run (scripted tool-capable mock, no network) on a plan with lead, bass,
drums and pad tracks: every specialist starts, is offered a tool loop and receives its track and guard facts; each
stages at least one proposal; nothing is applied.

**Acceptance Scenarios**:

1. **Given** an approved plan with lead, bass, drums and a pad, **When** the generation runs with a tool-capable mock,
   **Then** each of the five specialists runs once on its assigned track and its request names that track and carries
   the guard facts.
2. **Given** the same run, **When** it finishes, **Then** every specialist staged at least one proposal and the score of
   record is unchanged until the person approves.
3. **Given** the same run, **When** it finishes, **Then** the six provider-using coordinator roles (harmonic analyst,
   rhythmic analyst, mix/texture reviewer, music theorist, transition specialist, independent critic) still ran, as did
   the revision specialist and the reviewer.

---

### User Story 2 - The budget stays fair and bounded (Priority: P1)

The generation budget stays 32 provider calls. Adding five roles must not exceed it and must not let the first roles
spend it all.

**Why this priority**: Spend limits are owner rules; MG-607 already showed the earlier unfair split.

**Independent Test**: The mocked run counts provider calls: at most 32 in total; every provider role that runs while at
least two calls remain is offered a tool loop capped at its fair share.

**Acceptance Scenarios**:

1. **Given** 32 calls and 11 provider roles, **When** the session runs, **Then** total provider calls are at most 32 and no
   role's loop exceeds its fair share at the time it ran.
2. **Given** the budget runs out, **When** a later role runs, **Then** it runs offline and the run log says so (no silent
   switch).

---

### User Story 3 - The person sees what each role staged (Priority: P2)

The session report and the flow's final status say how many proposals each role staged, and the song keeps the plan's
length.

**Why this priority**: Research needs the per-role counts (P1 found critics staged nothing) and the length guard (MG-607
had short songs).

**Independent Test**: After the mocked run the report holds a per-role staged count for every role in the session and
the score's length is within 10% of the plan's total bars.

**Acceptance Scenarios**:

1. **Given** a finished run, **When** the report is read, **Then** it lists the staged count of every role (0 included).
2. **Given** a finished run, **When** the song's bars are compared with the plan's bars, **Then** they differ by at most 10%.

### Edge Cases

- A plan without a bass, drum or extra pitched track: that specialist records "no track" and runs analysis only.
- A locked track: the specialist's proposals are refused by the lock check (invalid) and nothing is staged for it.
- A provider without tool use: each specialist uses the single request (as MG-611), still with the guard facts.
- Offline flow (plan from the offline fallback): the specialists run offline and still stage native proposals.
- Two specialists proposing overlapping cells: the review defers the later one as a conflict with a reason.
- Cancellation before or during a specialist: the coordinator checks for cancellation before every role and the
  role's tool loop checks it between turns, so a requested cancel stops the tool loop at its next turn; a provider
  request already in flight is not interrupted and is never resent. The session then ends Cancelled before the next role
  and before the review merge, so the cancelled run stages no further proposals (proposals staged earlier stay
  decidable) and nothing is applied.
- Step budget: the AI song role list has 13 roles - 3 analysts, music theorist, the 5 specialists, transition
  specialist, independent critic, revision specialist and the reviewer. The reviewer's merge is not counted as a step,
  so a run takes 12 role steps of the 16 allowed (4 to spare); a smaller step budget skips later roles with a logged
  reason. 11 of the 12 stepped roles may use the provider (all but the offline revision specialist).
- Resume of an interrupted durable run keeps the same role list; an older resume record without one uses the default roles.
- An unusable model answer from a specialist: its native candidate is kept and the fallback reason is logged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The coordinator MUST accept `form_specialist`, `melody_specialist`, `bass_specialist`,
  `rhythm_specialist` and `orchestrator` as runnable roles in the proposal stage, ordered after `music_theorist` and
  before `transition_specialist`.
- **FR-002**: The default coordinator session MUST keep its current roles and order; only sessions that list the
  specialists run them.
- **FR-003**: The AI song flow's generation MUST run the default session roles plus the five specialists.
- **FR-004**: Each specialist MUST be assigned at most one (track, section) window by the deterministic rule in
  Clarifications (only tracks with notes count; a specialist's section is the first plan section its track plays in,
  except the form specialist, which takes the last section of the next remaining pitched track that plays in two or
  more sections, else the melody track's last section); a specialist with no matching track MUST record the "no track"
  reason and stage nothing of its own; assignments of different roles MUST NOT share a (track, section) window.
- **FR-005**: Each specialist that may use the provider MUST be offered its MG-611 tool set through the existing tool
  policy and fair call share, and its request MUST name its track and section and carry the guard facts.
- **FR-006**: The guard facts MUST be measured from the session's snapshot, be labelled as guards (not quality
  judgements) and also be written to the run log.
- **FR-007**: Each specialist MUST stage its output only as proposals through the review merge; nothing is applied
  without the person's approval; locked material is never changed. Every specialist proposal (native candidate,
  fallback regeneration or tool proposal) MUST pass the same merge checks as other roles' proposals: it is refused as
  invalid when prepared on a sequence or content revision other than the merge base (stale base), when its dry run
  fails, or when the dry run reports a lock violation; only proposals that pass are staged.
- **FR-008a** (fair share, measurable): Each provider role's call allowance MUST be computed when the role starts as the fair share
  ceil(L / R), where L is the session's provider calls left and R is the number of provider-using roles from this role up
  to the reviewer (11 at the first analyst of an AI song run: 32 calls give 3 calls each at the start); a tool loop is
  offered only when at least 2 calls are left and gets min(max(per-role limit, tool turns), L, max(2, fair share)) calls.
- **FR-008**: Total provider calls of a generation MUST stay within the session budget (32 in the AI song flow).
- **FR-009**: The session report MUST record the number of staged proposals per role, and the run log MUST hold one line
  with those counts when specialists ran; the flow's final status MUST name the counts.
- **FR-010**: The resume record of a durable run MUST keep the role list so a resumed run runs the same roles.
- **FR-011**: No benefit or quality claim is made; mock runs are labelled as mocks.
- **FR-012**: The specialist request MUST carry only symbolic song data (role, track and section names, numbers) and pass
  the existing prompt-minimization check; no paths, credentials or raw transcripts; no connection is made without the
  flow's existing consent, and offline runs make no provider call.
- **FR-013**: The per-role staged counts MUST appear in the flow's existing status text, which is plain text, keyboard
  selectable and exposed to assistive technology (no new control, no mouse-only path).

### Key Entities

- **Specialist assignment**: role, track, section (plan section name), reason when no track.
- **Guard facts**: per-track measured numbers listed in Clarifications, plus their label.
- **Staged count per role**: role -> number of proposals staged for approval in the session.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the mocked AI song run, 5 of 5 specialists run on their assigned tracks with a tool loop offered and the
  guard facts in their requests.
- **SC-002**: Provider calls of the run are at most 32.
- **SC-003**: Each of the 5 specialists stages at least 1 proposal; 0 changes are applied without approval.
- **SC-004**: The song's length is within 10% of the plan's total bars.
- **SC-005**: The six provider-using coordinator roles each start once in the run.
- **SC-006**: Existing coordinator, role tool-use and AI song flow tests pass unchanged except where they asserted that
  the melody specialist is not runnable. The regression suites that must stay green are named: `core.specialist_roles`,
  `core.role_tool_use`, `core.ai_song_flow`, `test_orch_coordination`, `test_ai_song_flow`, `test_composer_resume_run`,
  the composer/journeys suites, `usability.task_success_smoke` (its oracle of at most 32 provider calls), the role
  catalog, full-song and agentviz tests, and the `governance.*`/`docs.*` checks.
- **SC-007**: Evidence in `.autonomy/evidence/MG-614/`: the red-phase log (`red-phase.log`) recorded before the
  implementation, raw test logs of the targeted Release run (`ctest-release-targeted.log`), the core-only Release run
  (`ctest-core-release.log`) and the `governance.*`/`docs.*` run (`ctest-governance-docs.log`), the mocked-run summary
  (`mock-run-summary.txt`) labelled as a mock (not a real model) and a README naming the source revision; no benefit
  claimed.

## Assumptions

- MG-613 (predecessor in the plan) is not required for this work; it may be recorded later (divergence noted).
- The scripted mock provider is a protocol test; real-provider validation (Claude, Qwen) needs a new owner cap and is out
  of scope here.
- `percussion_specialist`, `genre_specialist`, `harmony_specialist`, `counterpoint_specialist` and
  `expression_specialist` stay outside the flow.

## Non-goals

- No change to the plan prompt, the critics' prompts, metrics, lint or the album layer (other Round 5 features).
- No claim that the specialists improve songs.
- No new tools, no new provider paths, no network.
