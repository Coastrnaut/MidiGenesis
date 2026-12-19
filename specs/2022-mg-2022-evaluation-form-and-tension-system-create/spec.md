# Feature Specification: Extensions run with no network on Linux and macOS

**Feature Branch**: `feat/g017-evaluation`
**Created**: 2026-12-19
**Status**: Draft
**Input**: MG-2022 AC-1: "Extensions run isolated with no network on macOS and Linux. Test platform.extension_isolation
[fail: An extension opens a socket on Linux.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: What happens when isolation cannot be set up on Linux or macOS? → A: The extension is refused (it never runs without isolation) with a message saying why.
- Q: Does "no network" include local machine connections? → A: Yes: no internet or local network connections of any family except local inter-process sockets the operating system gives every process (Unix domain); the extension talks to the studio only through its pipes.
- Q: What about Windows? → A: Unchanged in this feature (outside the acceptance); the host reports per extension whether it runs isolated, so Windows reports "not isolated".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An enabled extension cannot reach the network (Priority: P1)

A person enables a third-party extension (a generator that runs as its own process). On Linux and macOS the extension runs
inside an isolation that blocks network access, so even a misbehaving extension cannot send the person's music or data
anywhere or download anything.

**Why this priority**: the product's offline default promises zero outbound connections unless the person enables a
provider; an extension must not be a way around that.

**Independent Test**: enable a probe extension that tries to open internet sockets (IPv4 and IPv6) when asked to
generate; on Linux and macOS every attempt is refused while the extension otherwise works (its generated notes arrive).

**Acceptance Scenarios**:

1. **Given** Linux or macOS and an enabled extension, **When** the extension tries to open an internet socket, **Then**
   the attempt fails and nothing is sent.
2. **Given** the same extension, **When** it is asked to generate, **Then** its notes still arrive through the normal
   extension channel.
3. **Given** the host, **When** it reports on the enabled extension, **Then** it says the extension runs isolated with no
   network.

---

### User Story 2 - No isolation, no extension (Priority: P1)

If the isolation cannot be set up (for example an unsupported processor type), the extension does not run at all, and the
person sees why.

**Why this priority**: an extension silently running without isolation would break the promise of story 1.

**Independent Test**: force the isolation to be unavailable; enabling is refused with an isolation error and no extension
process stays running.

**Acceptance Scenarios**:

1. **Given** isolation cannot be established, **When** the person enables the extension, **Then** enabling fails with a
   message naming the isolation, and the extension is not enabled.

---

### Edge Cases

- An extension that starts child processes: the isolation applies to them too (it is inherited).
- An extension that only uses its pipes (the normal case) works exactly as before.
- Other worker processes (not extensions) are unchanged.
- Windows: behaviour unchanged; reported as not isolated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On Linux and macOS, every enabled extension process and its children run with network access blocked: any
  attempt to get a usable internet (IPv4 or IPv6) socket fails: either the socket cannot be created or it cannot be bound or
  connected, even to the loopback address.
- **FR-002**: The extension's normal channel (its standard input and output) keeps working; generated notes arrive as before.
- **FR-003**: If the isolation cannot be set up on Linux or macOS, enabling the extension fails with an isolation error and
  the extension is not enabled (fail closed).
- **FR-004**: The host reports, per enabled extension, whether it runs isolated with no network.
- **FR-005**: Workers that are not extensions, and Windows extensions, behave as before.
- **FR-006**: The check `platform.extension_isolation` enables a probe extension that tries to create IPv4 and IPv6 sockets
  and bind them to the loopback address, and fails if any succeeds on Linux or macOS (and when the refused-isolation case
  is not refused); on Windows it reports the platform as outside the acceptance.

### Key Entities

- **Extension**: a user-enabled generator process (manifest, executable in its own folder).
- **Isolation status**: per enabled extension, isolated with no network or not.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On Linux and macOS, 0 of the probe's socket attempts succeed.
- **SC-002**: The probe extension still returns its notes (the extension works while isolated).
- **SC-003**: With isolation unavailable, 100% of enable attempts are refused.

## Assumptions

- Linux and macOS are development platforms with their own CI; the check runs there. Windows is the platform of record
  and is outside this acceptance.
- Extensions are trusted to be harmless only to the extent the isolation enforces; file access limits are not part of
  this feature.
