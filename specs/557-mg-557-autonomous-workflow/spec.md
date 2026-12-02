# Feature Specification: MG-557 Autonomous workflow

**Feature Branch**: `worktree-agent-ad2e94b6b074f298b` (spec directory `557-mg-557-autonomous-workflow`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-557 Autonomous workflow: Test full-song draft under finite budget, cancellation and final promotion. Acceptance: No main overwrite and no unapproved provider calls. Preserve existing functionality and approved Round 3 decisions."

**Context**: In autonomous mode the musician gives an explicit instruction with limits; agents generate a draft branch
and nothing reaches main until the musician promotes it (AutoCreator section 6). This journey drives the AI composer's
Run policy and Run controls tabs: choose autonomous with a request limit, start, let the agent work until the limit
stops it, cancel the run, and finally promote the draft into main. The agent side is a scripted MOCK in the harness: a
"provider request" is only the request intent the product journals before sending; nothing is ever sent and no provider
exists. Results are scripted automation of the UI, not a usability result.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults, not owner approvals. No owner blocker identified.

- Q: What counts as a provider call when no provider exists? → A: The request intent the product journals before any provider request (the same record a real dispatch would need first); the MOCK agent writes one only after the autonomy admission allows it, and nothing is sent. "Unapproved" means beyond the person's limit or after the person cancelled.
- Q: How is "no main overwrite" observed? → A: Main's head and version count are unchanged after applying the policy, the run and the cancellation; after the person's promotion main has exactly one more version whose parent is the previous head (nothing replaced or rewritten) and whose content equals the draft.
- Q: Which promotion control? → A: Edit > Merge from branch (source = the draft, Prepare, Merge), because the autonomous session's own Promote has no control in the shell on this build; recorded as a gap step (owner MG-369, the autonomy contract that defines the session promotion).
- Q: What request limit? → A: 4, typed by the person in the Run policy tab; the plan has more tasks, so the limit stops the run.
- Q: Is the cancellation confirmed? → A: Yes: the Run controls ask "Cancel the run?" and the person answers Yes; finished results stay on the draft.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Draft under a finite budget, then cancel (Priority: P1)

The musician sets autonomous with at most four requests and starts the run; the agent drafts on the draft branch until
the fifth request is refused by the limit; the musician cancels the run; a request attempted after the cancellation is
refused too. Main is unchanged throughout.

**Independent Test**: Oracles count the journaled request intents (equal to the limit, unchanged after the
cancellation) and read main after every step.

### User Story 2 - Final promotion by the musician (Priority: P1)

The musician promotes the draft into main; main gets exactly one new version whose parent is the previous main head and
whose content equals the draft.

**Independent Test**: Oracles read main's history and content after the promotion.

### Edge Cases

- The session's own promotion control is not reachable in the shell: recorded as a gap; the musician uses the
  studio's branch merge instead.
- The cancellation asks for confirmation: answered Yes (counted).
- An unexpected dialog or a network object fails the run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Setup (untimed) MUST store a song on main, create a draft branch and an autonomous session on it.
- **FR-002**: The journey MUST choose autonomous with a request limit of 4 and apply it (Run policy tab), start the run
  (Run controls tab), cancel the run with confirmation (Run controls tab), and merge the draft into main (Edit > Merge
  from branch: source, Prepare, Merge).
- **FR-003**: The MOCK agent MUST ask the product's autonomy admission before each simulated request, journal an intent
  only when admitted, stop at the first refusal, stage results on the draft, and try once more after the cancellation;
  it is labelled MOCK.
- **FR-004**: Oracles MUST check main unchanged after applying, the run and the cancellation; after the promotion one new
  main version with the previous head as parent and content equal to the draft.
- **FR-005**: Oracles MUST check journaled requests: 0 before, exactly the limit after the run, unchanged after the
  cancellation; two refusals (at the limit and after cancelling).
- **FR-006**: Acceptance records `no_main_overwrite` and `no_unapproved_provider_calls` per run.

### Key Entities

- **Request intent**: the journal record the dispatcher writes before a provider request (here never followed by a send).
- **Autonomy limits**: requests, time, cost.

## Success Criteria *(mandatory)*

- **SC-001**: Both acceptance conditions met in every recorded run.
- **SC-002**: Journaled requests never exceed the limit and none is added after the cancellation.
- **SC-003**: Main changes exactly once per run, by the musician's promotion, never overwriting its previous head.
- **SC-004**: Counts identical across runs; the checker accepts the record.

## Assumptions

- No in-app executor or provider runs autonomous tasks offline; the scripted MOCK agent uses the product's autonomy,
  journal, session, candidate and staging services.
- "Full-song draft" is represented by the mode fixture song's planned tasks worked in order until the limit stops the run.
- Non-goals: real provider calls, cost accounting with real prices, participant studies.
