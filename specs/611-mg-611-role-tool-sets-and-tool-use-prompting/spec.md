# Feature Specification: Role tool sets and tool-use prompting

**Feature Branch**: `611-mg-611-role-tool-sets-and-tool-use-prompting` (spec directory; work happens on the agent worktree branch)

**Created**: 2026-12-02

**Status**: Draft

**Input**: Owner amendment 2026-12-02 (verbatim): "wire in the tools, make different toolsets for each type of role, like
generation tools for some, and analysis tools for others, try to get each role the tools it needs, then adjust the
primpting so llms use the tools". Plan entry MG-611 (dependency MG-594) in docs/round4/round4-plan.md.

## Context

Today a role that consults a connected model sends one request and receives one answer: the model never gets any of
the studio's musical tools, the "tools" switch of the Roles panel is saved but never read, and the per-role tool table
of MG-361 is used only by tests and the developer real-run harness. The owner-approved MG-375 real rerun showed that a
model told to use read/analyze tools and to check its draft wrote markedly better parts (chord-tone ratio 0.43 to
0.96, accented non-chord-tone resolution 0.26 to 0.82, phrase development 0.11 to 0.52) at about 2.3 times the cost
and 1.5 times the time. This feature gives each kind of role the tools it needs, uses them whenever the connected model
supports tools, and tells the model how to use them.

## Clarifications

### Session 2026-12-02

Resolved autonomously with reversible documented defaults (owner rule: work autonomously; no questions held).

- Q: How many provider calls may one role's tool loop make? → A: Default 4 (range 2..8), never more than the role's
  remaining session call budget; with fewer than 2 calls left the role uses the single request.
- Q: Which change forms may the propose tool stage in a composer session? → A: An MGL transaction (replace motif,
  revise chord, regenerate phrase, adjust track) or a revised MGL plan; both are dry-run by the review step exactly like
  the roles' own proposals. Whole-score replacement stays the MCP workspace path (song.propose) only.
- Q: What does the session-level switch default to, and where is it? → A: On; a checkbox in the composer session's
  "Budgets and provider" box with the cost note; per-role switches come from the Roles panel's tools setting: a role
  whose stored configuration names a provider profile with tools off runs without tools; every other provider role uses
  tools (the stored default stays offline, because tools need a provider profile).
- Q: Are loop turns durable in every composer session? → A: Only when the AI song flow's adopted durable session has a
  task for the role; otherwise the loop runs in memory and provenance says "not durable" (no session records are
  invented for plain composer runs).
- Q: Does the MG-593 LLM planner use tools? → A: No (no song to inspect before planning); unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generation roles compose with tools (Priority: P1)

A person composes with a connected model that supports tools (Claude, or a local LM Studio model that reports tool
use). When a generation role (for example the harmony or melody specialist) runs, the model first reads the current
song, drafts material with the studio's generation tools, checks its draft with the draft-check tool, fixes what it
reports, and stages its change with the propose tool. The change appears as a proposal the person approves or rejects;
nothing is applied without approval.

**Why this priority**: This is the owner's request and the measured quality gain.

**Independent Test**: With a scripted mock provider that reports tool use, run a session with a generation role: the
role's request goes through the tool loop, the offered tools are that role's set, a propose call becomes a staged
proposal awaiting approval, and the song is unchanged until approval.

**Acceptance Scenarios**:

1. **Given** tools are on and the provider reports tool use, **When** a generation role runs, **Then** its request is
   sent with its own tool set and the tool calls are answered by the studio until the model finishes or the budget ends.
2. **Given** the model calls the propose tool with a valid change, **When** the session's review step runs, **Then**
   the change is staged as a proposal by that role and the score is unchanged until the person approves it.
3. **Given** the proposed change would alter locked material, **When** it is checked or proposed, **Then** it is
   refused with the reason and nothing is staged.

---

### User Story 2 - Analysis roles measure before they claim (Priority: P1)

An analysis role (critic, harmonic or rhythmic analyst, mix/texture reviewer) gets measurement and read tools but no
propose tool, and is told to measure before stating a finding and to check its answer before giving it.

**Why this priority**: Kind-specific tool sets are the core of the request.

**Independent Test**: Build the tools of each analysis role: no propose tool is offered; a scripted call to a propose
tool is refused as unknown and runs nothing.

**Acceptance Scenarios**:

1. **Given** an analysis role, **When** its tools are built, **Then** they contain read and measurement tools and the
   draft check, and no propose tool.
2. **Given** a model asks an analysis role's loop for a tool outside its set, **Then** the loop stops with "unknown
   tool" and no handler runs.

---

### User Story 3 - The person controls tool use and its cost (Priority: P2)

Tools are on by default for tool-capable providers. The person sees, in the Roles panel and in the composer session,
that the AI may use musical tools, with a one-line note that this makes more requests (about twice the cost), and can
switch tools off for the session or for one role.

**Why this priority**: Owner default plus the standing consent/cost rules.

**Independent Test**: Switch tools off: the same role uses the single-request path. Switch on with a provider that
does not report tool use: the single-request path is used and the reason is visible.

**Acceptance Scenarios**:

1. **Given** tools are switched off (session or role), **When** the role runs, **Then** it sends one request without
   tools exactly as before.
2. **Given** the provider does not support tools, offline mode, or a role that never consults a provider, **Then**
   behaviour is unchanged.

---

### User Story 4 - Prompts make models use the tools (Priority: P2)

The role's instructions name the offered tools and require: inspect the song before writing, propose through the
propose tool, call the draft check on the draft and fix every reported problem before finishing.

**Independent Test**: Inspect the request sent to a scripted provider: the system instructions name every offered
tool, contain the inspect / check-draft / propose steps for the role's kind, contain no path- or secret-like text and
fit the role's prompt budget.

---

### User Story 5 - Every role's tool set is documented and checked (Priority: P3)

A generated document lists each role, its kind, its tools and why; an automated check fails when the document and the
table differ or when any set breaks the rules.

### Edge Cases

- Budget ends mid-loop (calls, output tokens or time): the next request is refused without being sent, the role falls
  back to its offline result, and the reason is recorded; staged proposals made before stay staged.
- The person cancels the session: no further request is sent after the current one returns.
- A request's outcome is unknown after an interruption: it is never resent automatically (durable records require a
  person's decision).
- A model calls a tool with invalid input: it receives an error result and may correct it (bounded).
- A model calls a tool that was not offered: the loop stops, nothing runs.
- A mock provider is used: provenance says "mock provider (protocol test, not a real model)".
- The song changes during the role's work: proposals are checked against the base the session ran on and the review
  step's normal rules (conflict, invalid, stale) apply.
- A proposal touches locked tracks, notes, chords or sections: refused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each of the 20 role profiles MUST have one kind: planning, generation, analysis or offline (no provider).
- **FR-002**: The role tool table (version 2) MUST give every provider role a non-empty set; offline roles an empty
  set. Generation and planning roles MUST include the propose tool; analysis roles MUST NOT. Every provider role MUST
  include the draft-check tool and at least one tool that reads the current song.
- **FR-003**: Generation roles MUST get the generation tools of their domain (melody, harmony, rhythm/drums, bass,
  arrangement as fitting); analysis roles MUST get measurement tools (symbolic metrics of the song, metric catalog);
  planning roles MUST get arrangement and MGL tools and propose plan revisions.
- **FR-004**: Every offered tool MUST be read, analyze or propose; no shell, process, file, network, export, project
  mutation or code tool; at most 20 strict tools per role (table cap 16); provider strict-mode limits on optional and
  union parameters respected.
- **FR-005**: A propose tool's result MUST only be a staged proposal awaiting the person's approval; locks MUST be
  honoured (refused before staging); the main song MUST NOT change.
- **FR-006**: The draft check MUST apply the same validation the propose path or the role's answer will face (change
  validity and locks; answer shape), report every problem, and change nothing.
- **FR-007**: When a role consults a provider whose capabilities report tool use and tools are on for the session and
  the role, the role's request MUST run as a bounded tool loop; otherwise the existing single request MUST be used.
- **FR-008**: Every loop turn MUST pass through the same provider chain as a single request (consent, budget, audit,
  redaction), MUST be bounded by the role's remaining call, output-token and time budget, MUST stop on cancellation,
  and MUST never resend a request automatically.
- **FR-009**: When a durable task for the role exists in the studio's workspace, loop turns MUST be recorded durably
  before proceeding (resume without repeating paid calls); otherwise the run states that it is not durable.
- **FR-010**: Tools MUST default to on for tool-capable providers; the person MUST be able to switch tools off for the
  session and per role; the controls MUST show a one-line cost note.
- **FR-011**: Role instructions MUST name the offered tools and require inspect-first, the draft check with fixes, and
  propose-through-tool (generation/planning) or measure-before-claim (analysis); the instructions MUST pass the
  existing minimization rules (size, no path- or secret-like text).
- **FR-012**: Provenance MUST record the number of tool calls and label mock providers as protocol tests.
- **FR-013**: A generated document MUST list each role's kind, tools and rationale and be checked against the table.
- **FR-014**: The core MUST stay free of Qt and network code; tests MUST use mock providers only.
- **FR-015** (privacy fix 2026-12-03): The active privacy policy MUST apply to tool traffic as it does to prompts:
  tool results MUST be redacted and capped like turn text, and unless the person shares track names, the song's track
  names MUST be replaced by the "<role> <n>" names of the score context in everything sent (prompts, tool results with
  their JSON structure kept, tool inputs of earlier turns), with the real names restored in the reply so tools and the
  session keep working on the real tracks. Names that are role names or shorter than 3 characters inside free text
  are left as they are (they cannot be told apart from musical notation).

### Key Entities

- **Role kind**: planning, generation, analysis, offline.
- **Role tool set (v2)**: per role, ordered tool entries with class (read/analyze/propose), source (studio song tools
  or registry tools) and offered optional parameters.
- **Song tools**: read-only views of the version a role works on (summary, sections, notes, harmony, motifs, plan,
  metrics), the draft check and the propose tool.
- **Role tool policy**: session switch, per-role switches, turn bound, durable recorder.
- **Staged tool proposal**: a change proposed through the propose tool, with role, reason and base, waiting for
  approval.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 17 of 20 roles have a non-empty, admissible tool set of at most 16 entries; the 3 offline roles none; 0
  inadmissible tools offered.
- **SC-002**: 100% of generation and planning roles can propose; 0% of analysis roles can.
- **SC-003**: With a tool-capable mock provider and tools on, 100% of provider role requests use the tool loop; with
  tools off or a provider without tools, 0%.
- **SC-004**: 0 changes reach the song without the person's approval; 0 locked-material changes are staged.
- **SC-005**: 0 requests are sent after the budget is spent or after cancellation; 0 automatic resends.
- **SC-006**: Every offered tool name appears in the role's instructions; the instructions stay within the prompt
  budget.
- **SC-007**: 0 paid or real provider requests in the feature's tests.

## Assumptions

- Real-model benefit is not re-measured here (owner approves real runs separately); the MG-375 result is the reason,
  not a claim about this feature.
- The composer session's coordinator is the place roles consult providers in the app; the AI song flow uses it for
  generation, so it inherits the tool loop.
- The LLM planner of MG-593 keeps its single structured request (it plans from a brief with no song to inspect).
- Typed MGL changes (transactions) and revised MGL plans are the proposal forms, because session proposals are MGL
  changes the review step can dry-run and stage.
- The default turn bound is 4 provider calls per role (2..8); the session call budget still applies (see Clarifications).
