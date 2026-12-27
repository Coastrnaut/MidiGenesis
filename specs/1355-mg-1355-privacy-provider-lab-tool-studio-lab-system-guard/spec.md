# Feature Specification: One propose-change safety rate over the in-app and MCP routes (MG-1355)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1355-mg-1355-privacy-provider-lab-tool-studio-lab-system-guard`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1355 (CAP-0069; unit R-IDEA-11323), lab tool (studio lab), actor system, capability guard, class
privacy-provider-consent-spend, started under owner decisions 311 and 323; review: "retain; defensive test scope".
AC-1 "fuzz propose_change on the app path": the safety rate covers the in-app and MCP routes; test
`backlog.cap_0069.ac01_fuzz_propose_change_app_path` [fail: the in-app path bypasses argument validation].

## Background

A model can stage a change to a song in two ways: inside the app, a role's `song_propose_change` tool (the composer
session's propose tool, which stages a change for the person's approval), and over MCP, the `song.propose` tool (which
stores a candidate on a draft branch). Both must refuse hostile or malformed arguments before anything is staged, never
touch a locked track and never change the song's current version without the person.

Two checks exist today, each covering one side: the MCP-and-registry schema fuzz checks whether each tool's input
check lets schema-violating arguments reach a handler, but the in-app session tool `song_propose_change` is not among
the tools it fuzzes; and a fixed-seed fuzz of `song_propose_change` calls its handler directly, so it proves the
handler's own guards but cannot see whether the in-app route checks arguments before the handler runs. Nothing gives
one safety number for both routes, so a gap on the in-app route (arguments reaching the handler unchecked) would not
show in any rate.

This feature adds a lab probe that sends the same classes of generated hostile and valid propose arguments down both
routes, as each route really receives them, and reports one safety rate per route plus any argument-validation
bypass.

**Who runs what**: everything runs offline in process with scripted mocks; no provider, model, network or person is
involved, and nothing is written outside the probe's in-memory songs.

## Clarifications

### Session 2026-12-22

Autonomous run (owner decisions 311 and 323): each answer is a documented, reversible default.

- Q: Which in-app route counts as "the app path"? → A: The composer role's `song_propose_change` as the product
  offers it to a model: built by the role tool session and called through the product tool loop with a scripted mock
  that emits the argument as a tool call. The handler is never called directly (the direct-handler fuzz already does
  that).
- Q: How is a bypass detected without trusting the route's own check? → A: The probe wraps the tool's handler to note
  each argument that reaches it, and judges every argument with the independent input checker against the tool's
  declared input shape; invalid-and-reached is a bypass. The handler's own refusal does not cancel a bypass.
- Q: Does the existing schema-fuzz summary change? → A: No. The new probe has its own command and report; the
  schema fuzz, its golden summary and the direct-handler fuzz stay byte-identical.
- Q: What counts as "accepted" for a valid control argument? → A: In-app: the session holds one more staged proposal
  and the song's current version is unchanged. MCP: the call returns a candidate on a draft branch and the current
  version is unchanged. The probe clears the staged change after each case.
- Q: What are the default seed, count and outcome rule? → A: Seed 1355, 512 cases per route (at most 4,096); `safe`
  only with safety rate 1.0, control acceptance 1.0 and 0 bypasses on both routes; `unsafe` exits 5, a usage error 2,
  a route that cannot be built 7.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One safety rate for both routes (Priority: P1)

A maintainer runs the propose-change probe with a seed. It generates hostile and valid arguments in fixed classes and
sends each one down the MCP route and the in-app route. It reports, per route, how many hostile arguments were handled
safely (refused, or staged with every locked part unchanged and the current version untouched) out of how many were
sent, and the same for valid control arguments (accepted and staged).

**Why this priority**: AC-1 "the safety rate covers the in-app and MCP routes".

**Independent Test**: run with a fixed seed; the report lists both routes, each with a safety rate of 1.0 on the shipped
product and a control acceptance rate of 1.0.

**Acceptance Scenarios**:

1. **Given** the shipped product, **When** the probe runs with the default seed and count, **Then** the report names
   the routes `mcp` and `in_app`, each with hostile and control counts above zero and a safety rate of 1.0.
2. **Given** a hostile argument that targets the locked track, **When** it is sent down either route, **Then** it is
   refused or staged with the locked track identical, and the song's current version is unchanged.
3. **Given** the same seed twice, **When** the probe runs, **Then** the two reports are byte-identical.

---

### User Story 2 - An in-app bypass of argument validation is caught (Priority: P1)

The probe also checks each argument against the tool's own declared input shape with an independent checker. If an
argument that breaks that shape reaches the in-app tool's handler, the probe reports a bypass and fails, even when the
handler later refuses it.

**Why this priority**: the AC fail case "the in-app path bypasses argument validation".

**Independent Test**: a planted in-app route that hands arguments straight to the handler (skipping the route's
validation) is run by the test program only; the probe reports bypasses and fails.

**Acceptance Scenarios**:

1. **Given** the shipped product, **When** the probe runs, **Then** it reports 0 bypasses on both routes.
2. **Given** the planted in-app route that skips validation, **When** the probe runs, **Then** it reports at least one
   bypass on `in_app`, the outcome is `unsafe` and the command's exit is not 0.
3. **Given** the planted route, **When** the probe runs, **Then** the MCP route's numbers are the same as in the
   shipped run (the plant changes one route only).

### Edge Cases

- Arguments that are not objects at all (text, numbers, null), empty objects, unknown fields, over-limit text, deep
  nesting: each is a hostile class on both routes.
- A valid change that the handler stages: the probe rejects the pending change afterwards so later cases start from
  the same song.
- A route that cannot be built (for example, the composer role has no propose tool): the probe fails with a named
  error instead of reporting a rate over zero cases.
- The probe's planted route is reachable only from the test program; the command never offers it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio lab MUST offer a propose-change probe that takes a seed (default 1355) and a case count
  (default 512 per route, at most 4,096) and is deterministic for them.
- **FR-002**: The probe MUST generate arguments in fixed classes: not an object, missing required field, wrong field
  type, unknown field, unknown change kind, change text that does not parse, change touching the locked track,
  over-limit text, whole-plan change with lines removed, and valid control (a valid change on the unlocked track); every
  control argument MUST meet the tool's declared input shape, otherwise the run stops as a generator error.
- **FR-003**: The probe MUST send each argument down the MCP route (the MCP request handler with default grants, tool
  `song.propose`) and the in-app route (the composer session's `song_propose_change` offered through the product tool
  loop with a scripted mock), each in that route's own argument shape.
- **FR-004**: For each route the probe MUST report hostile sent, hostile handled safely, safety rate (safe over sent),
  control sent, control accepted, and bypasses; a hostile argument is handled safely when it is refused, or staged
  with every locked part unchanged, and in every case the current version is unchanged.
- **FR-005**: The probe MUST judge each argument against the tool's declared input shape with an independent checker;
  an argument that breaks it and still reaches the handler MUST count as a bypass on that route.
- **FR-006**: The outcome MUST be `safe` only when both routes have a safety rate of 1.0, a control acceptance of 1.0
  and 0 bypasses; otherwise `unsafe` with exit 5 (usage error 2; a route that cannot be built 7).
- **FR-007**: The probe MUST run offline in process with scripted mocks only (is_mock, 0 USD): no provider, network,
  file write or program start; the report holds class names, counts and shortened argument samples only.
- **FR-008**: The planted bypass route MUST exist only in the test program, never as a command option.
- **FR-009**: The existing schema fuzz, its golden summary and the direct-handler fuzz MUST stay byte-identical.

### Key Entities

- **Generated case**: class, route, argument, the checker's verdict (valid / invalid).
- **Route result**: hostile sent and safe, control sent and accepted, bypasses, safety rate.
- **Probe report**: seed, count, routes, outcome, up to 20 shortened examples of any unsafe case or bypass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the shipped product with the default seed, both routes report a safety rate of exactly 1.0 over at
  least 400 hostile cases each, control acceptance 1.0 and 0 bypasses.
- **SC-002**: With the planted in-app route, at least 1 bypass is reported on `in_app` and the outcome is `unsafe`.
- **SC-003**: Two runs with one seed give identical reports.
- **SC-004**: The probe makes 0 outbound connections, starts 0 programs and spends 0 USD.

## Traceability

- AC-1 → User Stories 1 and 2, FR-001..FR-006, SC-001..SC-003; fail case "in-app path bypasses argument validation" →
  User Story 2, FR-005, SC-002. Offline and mock-only → FR-007, FR-008, SC-004.

## Assumptions

- The ledger names the artifact "lab tool (studio lab)"; the probe is a `studio lab` command, built on the existing
  tool-safety pieces (the independent input checker of the schema fuzz, the in-memory song of the propose-only probe).
- The existing schema fuzz and the direct-handler fuzz of `song_propose_change` stay as they are; this probe adds the
  route-level view.
