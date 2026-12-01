# Feature Specification: MG-575 AI composer guide

**Feature Branch**: `575-mg-575-ai-composer-guide`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-575 AI composer guide: Document modes, per-role routing, task map, consent, cost and interrupted work. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Clear difference between local and cloud, actual saved semantics. Preserve existing functionality and approved Round 3 decisions."

## Divergence note

MG-575 names MG-574 as its conservative predecessor, and the formal chain runs through MG-571 (release readiness gate),
none of which is recorded yet. The lead assigned MG-575..MG-577 to this documentation agent in parallel with MG-572..MG-574
(written by another agent). MG-575 consumes only behaviour that is already implemented and tested on main (provider
factory, consent, budgets, audit, transcripts, request journal, resume routing, offline fallback, cost view, run
policy, session controls, provider handoff, curated role tools). It changes no product code. It links to the
MG-572..MG-574 guides by their planned paths only where they exist when this feature is merged; otherwise it links to
the existing guides they will extend. If MG-571 later changes a release statement, this guide is revised by a later
commit, not silently.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults (owner rule "work autonomously"); no owner blocker found.

- Q: Where does the guide live and how is it found? → A: `docs/guides/ai-composer.md`, linked from the composer session guide and the provider operations guide; no in-app link (no code change).
- Q: How are the guide's checkable facts written? → A: A `## Source facts` table with columns Claim, File, Symbol, Test, Code; the checker reads only that table plus every backticked repository path and every link in the guide.
- Q: What counts as an existing test? → A: Either a CTest name registered by `add_test(NAME …)` or `mg_add_qtest(<stem> …)` in any tracked CMake file, or `<tracked file>::<function>` where the file contains that function name.
- Q: Which saved semantics are described, given two composer surfaces exist? → A: Both, separated: the legacy composer session panel (MG-221, in memory until approval, no workspace project needed) and the durable song session of a workspace project (Round 3, everything persisted before display). The guide states which features need a workspace project.
- Q: How are mock and replay results described? → A: As protocol tests, never as real model results; only the recorded MG-496, MG-494 and MG-375 runs are described as real, with their scope and limits.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand local versus cloud before enabling a model (Priority: P1)

A musician who has only used the offline composer wants to know what changes when they route roles to a local Qwen
server on their own computer or to Claude over the internet: who receives what, whether they are asked first, what it
costs and what happens if the connection drops.

**Why this priority**: The acceptance of MG-575 requires a clear difference between local and cloud. A wrong belief
here leads to unexpected network use or spending.

**Independent Test**: Read the "Local or cloud" section alone; every row of its comparison table (destination,
consent, cost, retention by the receiver, failure behaviour, what is saved) is backed by a named source file and a
test that the guide checker verifies exist.

**Acceptance Scenarios**:

1. **Given** the guide, **When** the reader looks up "consent", **Then** it states that Claude and any server on another
   computer always need consent for that destination and model, that a server on this computer needs none by default,
   and how to require it for local servers too.
2. **Given** the guide, **When** the reader looks up cost, **Then** it states that MidiGenesis ships no prices, that an
   unknown price is shown as unknown and never as zero, and that a local server costs no money but still counts
   requests and tokens.
3. **Given** the guide, **When** the reader compares retention, **Then** it says what MidiGenesis keeps, and that what the
   provider keeps is the provider's own statement or unknown, never a promise.

---

### User Story 2 - Choose a mode and route roles (Priority: P1)

The musician picks guided, collaborative or autonomous mode, sets per-role routing (offline, local, Claude) and wants
to know exactly what agents may do in each mode and where their output goes.

**Why this priority**: Modes and routing decide human control and which provider receives each task.

**Independent Test**: The modes section lists for each mode what needs approval, where agents may write and what
limits apply; each statement cites the header that implements it and a test.

**Acceptance Scenarios**:

1. **Given** autonomous mode, **When** the reader checks where results go, **Then** the guide states a draft branch only,
   with main changed only by the person's promotion, and the limits (requests, elapsed time, cost) recorded at start.
2. **Given** role routing, **When** a chosen provider profile is missing, **Then** the guide states the task fails with a
   reason and no other provider (remote or offline) is substituted.
3. **Given** curated role tools, **When** the reader asks what a model may call, **Then** the guide states at most 20
   strict tools per role, read/analyze/propose only, propose stores a candidate only, and no shell, file, network or
   code tools.

---

### User Story 3 - Know what is saved and what happens after an interruption (Priority: P1)

The musician's computer crashes or they close the studio while a provider request is running. They want to know
what was saved, whether anything is re-sent or charged twice, and how to continue.

**Why this priority**: Acceptance requires the actual saved semantics.

**Independent Test**: The "What is saved and when" table lists each moment (prompt/assignment before sending, budget
reservation, dispatch record, answer receipt, candidate, approval, checkpoint, close, reopen) with the record that is
written and the error code or state the person sees; each code exists in the source.

**Acceptance Scenarios**:

1. **Given** a request whose answer was lost, **When** the project is reopened, **Then** the guide states nothing is sent,
   the request is shown with an unknown outcome, and a retry needs the person's confirmation of a possible duplicate
   charge.
2. **Given** a rate limit or spend limit, **When** the work pauses, **Then** the guide states the pause is stored and
   resolved only by the person (wait and retry, continue offline, switch provider, cancel).
3. **Given** a saved candidate, **When** the studio shows it, **Then** the guide states it was stored before display and
   does not change the song until approved.

---

### User Story 4 - Follow the task map and cost view (Priority: P2)

The musician wants to see which role does which task in which order and how much each provider has used.

**Independent Test**: The task map section names the planned stages and their roles as implemented, and the cost
section names the cost and token view and its rules (estimates, lower bounds when a price is unknown).

**Acceptance Scenarios**:

1. **Given** the guide, **When** the reader looks at the task map, **Then** the stage order (lead plan, foundation,
   track/section tasks, orchestration, expression, review) and dependency rule are described as implemented.
2. **Given** the cost section, **When** a price is unknown, **Then** totals are described as lower bounds.

---

### User Story 5 - Know what real provider runs have shown (Priority: P3)

A reader wants to know whether Claude and local Qwen were actually used through this pipeline.

**Independent Test**: The evidence section cites the recorded real runs (MG-496 smoke, MG-494 crash-resume, MG-375
plan-only versus tool-use) with their limits, and makes no quality claim.

**Acceptance Scenarios**:

1. **Given** the evidence section, **When** a reader looks for quality claims, **Then** none exist; only what was run,
   its scope and limits.

### Edge Cases

- No workspace project open: transcript controls and durable session features say so; the guide states which features
  need a workspace project.
- Mock providers: labelled protocol tests, never real models; the guide says so.
- Offline-only roles (revision, reviewer, coordinator): always offline whatever the routing.
- Consent revoked mid-request: request cancelled, queued requests never start, regranting does not restart work.
- Budget exhausted: requests refused before sending, renewal opens a new period with earlier spending visible.
- Price unknown with a cost limit: reservation refused or approval needed.
- A guide statement that names a header, function or code that does not exist: the checker fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST contain a local-versus-cloud comparison covering destination, consent default, cost,
  retention by the receiver, failure handling and what MidiGenesis saves, for offline, local server, Claude and an
  approved server on another computer.
- **FR-002**: The guide MUST describe guided, collaborative and autonomous modes: what needs approval, where agents may
  write, limits, and how the run policy applies changes to future tasks only.
- **FR-003**: The guide MUST describe per-role routing: precedence task > role > default, offline-only roles, no silent
  substitution, and the curated per-role tool sets (at most 20, read/analyze/propose, propose stages only).
- **FR-004**: The guide MUST contain a task map of the planned stages and roles as implemented.
- **FR-005**: The guide MUST describe consent: when it is asked, scope (destination and model, session or persistent),
  revocation, and that reopening or resuming never grants consent.
- **FR-006**: The guide MUST describe cost: user-entered prices, reservation before sending, settlement, unknown costs,
  durable ledger, cost and token view, renewal.
- **FR-007**: The guide MUST contain a "what is saved and when" table of the actual durable records and states, from
  assignment through reopen, including the person-only decisions for unknown outcomes and pauses.
- **FR-008**: The guide MUST describe interrupted work: resume overview, retry with duplicate-charge acknowledgement,
  tool-loop resume (repeat-safe tools only rerun), offline fallback offers, provider handoff.
- **FR-009**: The guide MUST summarise the recorded real provider runs with scope and limits, and no quality claim.
- **FR-010**: Every header, class, function and error code the guide names in its source-facts table MUST exist in
  the source tree, and every test it names MUST exist; an executable checker registered in CTest MUST verify this
  together with link resolution, and a negative self-test MUST prove the checker detects each defect class.
- **FR-011**: The guide MUST NOT contain blanket privacy or retention promises (for example "never stored",
  "zero retention", "fully private") except as attributed provider statements, and MUST NOT contain e-mail addresses,
  user-profile paths or key-shaped text.
- **FR-012**: The guide MUST link to (not duplicate) the provider operations guide, the provider privacy notice, the
  composer session guide and the workspace CLI guide, and to MG-572..MG-574 guides only if present.
- **FR-013**: The guide MUST distinguish the legacy composer session panel (in memory until approval) from the
  durable song session of a workspace project, and say which features need a workspace project open.
- **FR-014**: Test references in the source-facts table MUST use one of two forms: a registered CTest name, or
  `<tracked file>::<function>`.

### Non-functional requirements

- **NFR-001**: Plain language, short sentences; consistent with the error and trust language (MG-310 terms).
- **NFR-002**: The checker uses the Python standard library only, runs offline with `python -I`, writes nothing, and
  finishes in under 10 seconds.
- **NFR-003**: No product behaviour changes; existing tests remain unchanged.

### Non-goals

- No new UI, no in-app help text, no code changes to providers or orchestration.
- No new real provider runs; no quality, listening or user-study claims.
- No duplication of the provider operations reference; the guide summarises and links.

### Error states the guide must explain

`consent` refusals, `budget.persistent_refused`, `budget.persistent_unavailable`, `ws.toolloop.confirmation`,
`ws.toolloop.not_permitted`, routing failures (missing or unavailable profile), pause states, `payload.mismatch`.

### Data ownership

- Musical work (versions, candidates, decisions) is in the person's workspace project and is never deleted by
  transcript deletion.
- Provider profile ids, ledger rows and audit rows hold no keys, e-mail addresses, prompts or paths.
- Retention on the receiver's side is governed by the receiver (Anthropic's statements, the local server's settings).

### Key Entities

- **Guide**: docs/guides/ai-composer.md, sections listed in FR-001..FR-009 plus a source-facts table.
- **Source fact**: claim, source file, symbol, test reference, optional error code.
- **Checker**: offline script verifying source facts, codes, links and forbidden claims; CTest registered with a
  negative self-test.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the headers, symbols, codes and tests in the guide's source-facts table resolve (checker: 0 defects).
- **SC-002**: The local-versus-cloud table covers 4 provider kinds x at least 6 aspects with no empty cell.
- **SC-003**: The saved-semantics table covers at least 9 moments from assignment to reopen.
- **SC-004**: The negative self-test detects 100% of its seeded defects (at least 6 classes).
- **SC-005**: 0 blanket retention promises and 0 unresolved relative links in the guide.

## Assumptions

- Main as of 2026-12-01 is the documented state; the per-edit undo amendment (MG-342) is not described here.
- Planned MG-572..MG-574 paths are unknown; the guide links them only if their files exist at merge time.
- The checker is shared with MG-576 and MG-577 (one script, per-guide facts), extended feature by feature.
- Research sources are not required for this guide's facts (they come from the code and recorded evidence); if any
  external source is cited it uses S960..S969.
