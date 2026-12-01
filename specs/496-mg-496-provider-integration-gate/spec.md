# Feature Specification: MG-496 Provider integration gate

**Feature Branch**: `worktree-agent-a43a21fbeef2d4aa8` (spec directory `496-mg-496-provider-integration-gate`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-496 Provider integration gate: Run offline, mock Claude/Qwen, consent revoke and
provider-switch scenarios; optional approved real smoke; include curated MCP tool-loop scenarios for Claude and Qwen.
Acceptance: All durable outputs survive; network count and actual/model evidence separate; tool calls bounded,
audited, grant- and lock-checked; tool use never bypasses consent or budget."

**Design basis**: autocreator.md section 6 (one factory for every outbound path with consent, privacy, budget,
audit and validation; offline works with no model configured; no silent fallback; durable outputs; owner amendment
2026-12-01 on curated per-role MCP tools for Claude and local Qwen) and the MG-482..MG-495 provider features, MG-361
role tools and MG-494 resume routing. The gate is an end-to-end check over these, not new provider behaviour.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. Owner
blocker recorded: the optional real smoke against Claude or LM Studio/Qwen needs the owner's approval of consent and
spend; it is not performed and stays owner-pending.

- Q: Which store does the gate use to prove durable outputs survive? → A: A real project file (SQLite workspace),
  closed and reopened; a canonical fingerprint of every durable record is compared before and after reopen.
- Q: How is "network count" measured? → A: With the process-wide counters of the single guarded transport and the host
  resolver (MG-292), read before and after the gate; both must be unchanged.
- Q: How are Claude and Qwen represented? → A: By scripted mocks installed through the factory's adapter seam, with the
  Claude adapter's configuration (remote, consent required through a consent store with a temporary settings file) and
  the local adapter's configuration (loopback endpoint, model qwen/qwen3.8-27b label); every response says mock.
- Q: Where does the report go? → A: The gate prints one JSON report line (network evidence, model evidence, refusals,
  durable record counts, real-smoke status); the ctest log saved as evidence holds it.
- Q: How is the lock check exercised? → A: The person locks a track on main; the role's propose call changes that
  track; the service refuses it and no candidate is staged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The provider pipeline holds together end to end (Priority: P1)

The owner wants one repeatable gate that exercises the whole provider pipeline the way the studio uses it - offline,
a Claude-like provider and a local-Qwen-like provider (both labelled mocks), consent given and revoked, a provider
paused by a rate limit and the work switched to the other provider by the musician - and shows that every result that
was produced is still there after the project is closed and reopened.

**Why this priority**: It is the integration acceptance for the provider routing group (MG-482..MG-496).

**Independent Test**: Run the gate on a real project file; reopen it; compare the durable records before and after.

**Acceptance Scenarios**:

1. **Given** no provider configured, **When** a composition task runs offline, **Then** it completes and the network
   attempt count does not change.
2. **Given** consent for the Claude-like provider, **When** a role request runs, **Then** it reaches the provider once,
   is audited, charged once in the budget ledger and its result is stored as a proposal.
3. **Given** consent is revoked, **When** the next request is attempted, **Then** it is refused before reaching the
   provider, nothing is charged, and earlier results remain.
4. **Given** the Claude-like provider answers "rate limited", **When** the musician switches the paused work to the
   local Qwen-like provider (with its consent), **Then** exactly one request goes to the new provider, none is retried
   at the old one, and both providers' records stay separate and complete.
5. **Given** the project is closed and reopened, **Then** every proposal, audit row, ledger row, journal entry, pause
   and tool-loop record produced above is present with the same identity and content.

---

### User Story 2 - Curated tool loops stay inside their limits (Priority: P1)

A role that uses the curated musical tools through Claude or local Qwen can read, analyze and propose, but only within
bounds: only the role's offered tools run, the number of calls per turn and turns per loop is bounded, every exchange is
audited with the tool names, a proposal is staged on a draft branch and never written to the accepted song, a proposal
that would change locked material is refused, and tool use never continues past a consent revocation or an exhausted
budget.

**Why this priority**: Amended acceptance for MG-496 (owner amendment 2026-12-01).

**Independent Test**: Scripted Claude-like and Qwen-like tool loops for a role over a real song with a locked track.

**Acceptance Scenarios**:

1. **Given** a curated role tool set, **When** the model calls an offered read tool and the propose tool, **Then** both
   run once, the proposal lands on a draft branch, the accepted song is unchanged.
2. **Given** the model calls a tool that was not offered, **Then** nothing runs and the loop stops.
3. **Given** the model proposes a change to a locked track, **Then** the proposal is refused and nothing is staged.
4. **Given** the model asks for more calls in one turn than allowed, or more turns than the loop bound, **Then** the
   loop stops at the bound.
5. **Given** consent is revoked during the loop, **When** the next turn would be sent, **Then** it is refused and no
   further tool runs.
6. **Given** the budget allows only two provider requests, **When** the loop needs three, **Then** the third is refused
   before reaching the provider and no further tool runs.
7. **Given** any of these loops, **Then** each provider exchange has one audit row listing the offered tools, and each
   send is charged once.

---

### User Story 3 - Evidence is honest about what was real (Priority: P2)

The gate's report separates the network evidence (attempts by the single guarded transport) from the model evidence
(which providers were mocks), states that no real provider was contacted, and records the optional real smoke as
pending the owner's approval.

**Why this priority**: Prevents mocked runs being read as real model evidence.

**Independent Test**: Read the generated report; check its fields against the run.

**Acceptance Scenarios**:

1. **Given** a gate run, **Then** the report lists network attempts (zero) separately from model exchanges (all mock).
2. **Given** no owner approval, **Then** the real smoke is recorded as owner-pending and not performed.

### Edge Cases

- Revocation between two turns of a tool loop; revocation before the first request.
- Budget exhausted exactly at a tool-loop turn.
- Pause followed by a switch without consent for the new provider: refused, nothing sent.
- Reopen in a second, read-only instance: records readable, nothing written or sent.
- A proposal against a base the person changed meanwhile: refused (stale), nothing staged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The gate MUST run entirely offline: every provider is a labelled mock reached through the real provider
  factory chain, and the guarded transport attempt count MUST be unchanged across the gate.
- **FR-002**: The gate MUST cover offline generation, Claude-like and Qwen-like requests, consent revocation, and a
  pause-then-switch to the other provider.
- **FR-003**: The gate MUST cover curated tool loops for both providers: offered tools only, per-turn and per-loop
  bounds, audit rows with tool names, staged proposals only, lock refusal, consent and budget refusals mid-loop.
- **FR-004**: Every durable output produced (proposals and candidate branches, audit rows, ledger attempts, journal
  entries, pauses and resolutions, assignment changes, tool-loop records) MUST be present and identical after
  close/reopen of a project file.
- **FR-005**: The gate MUST produce a report that keeps network evidence and model evidence separate, labels mocks as
  mocks and records the real smoke as owner-pending.
- **FR-006**: No provider request MUST bypass consent, budget, privacy, audit or validation, including requests made
  inside a tool loop.
- **FR-007**: Existing provider tests MUST stay green (regression).

### Key Entities

- **Gate scenario**: a named step with its expected provider calls, refusals and durable records.
- **Gate report**: network attempts, host lookups, model exchanges per provider (mock flag), refusals by code,
  durable record counts before/after reopen, real-smoke status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 network attempts during the whole gate.
- **SC-002**: 100% of durable records produced are present and identical after reopen.
- **SC-003**: 0 provider calls after a consent revocation or budget exhaustion; 0 tool runs after them.
- **SC-004**: 0 changes to the accepted song from tool loops; 100% of locked-material proposals refused.
- **SC-005**: Report states mock for 100% of model exchanges and owner-pending for the real smoke.

## Assumptions

- "Claude" and "Qwen" are mocks shaped like each adapter (remote with consent required; loopback local); the real
  adapters are not contacted. A real smoke needs the owner's approval of spend and is not part of this run.
- MG-495 (provider privacy review) is not a code dependency of this gate; the gate exercises the privacy layer that
  exists.

## Non-goals

- Real provider calls, measuring model quality, UI dialogs.
