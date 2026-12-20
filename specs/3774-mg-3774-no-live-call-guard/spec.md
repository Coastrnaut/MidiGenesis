# Feature Specification: No live model call outside a consented run (probe and test guard)

**Feature Branch**: `feat/mg-3774-no-live-call`

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3774 (lead decision under owner decision 322, after the 2026-12-20 MG-3773 probe incident: a probe ran
`claude -p /usage` from Git Bash, which rewrote `/usage` into a Windows path, so 8 one-line prompts reached the model on
the owner's subscription). Every live model route refuses while `MG_NO_LIVE_CALLS=1` is set; CTest sets it for every
test; the usage reader accepts only the literal `/usage` argument and never passes through a shell.

## Clarifications

### Session 2026-12-20

- Q: Does the provider factory need its own check, in addition to the transport and the program launcher? → A: No separate refusal; every provider the factory builds sends through the transport or the launcher, so those two are the single choke points. A test builds live providers through the factory under the switch and sees `provider.live_refused` (FR-012).
- Q: Is the tool-bridge client of the paid runs (the CLI tool loop that starts Claude Code itself) covered? → A: Yes; its own program start applies the same launcher rule before starting (FR-001).
- Q: What happens to a test that points a local provider at a loopback port with nothing listening (the "LM Studio not running" cases)? → A: Under the switch it is refused with `provider.live_refused` unless the test registers that port as a planted stand-in; tests whose assertions depend on the connection error register the port (FR-003).
- Q: Which value turns the switch on? → A: Exactly `1`; any other value or absence means off (Edge Cases, FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A probe or test can never reach a real model (Priority: P1)

An engineer, an agent or a test runs a MidiGenesis program (studio, factory, usage reader, experiment client) with
`MG_NO_LIVE_CALLS=1` set. Whatever route the program would take to a real model - the Claude Code program, the Claude
API, an approved compatible HTTPS endpoint, or a local LM Studio server - it stops before starting any process or
opening any connection, names the refusal `provider.live_refused`, and writes one log line saying so. Mock and replay
routes keep working.

**Why this priority**: the incident cost real subscription usage and could have sent project text; this is the safety
floor every other part relies on.

**Independent Test**: with the variable set, ask each live route to send (or to read usage, or to probe the program's
version) against a real-looking target; each answers `provider.live_refused`, no process starts, no connection is made,
and the refusal line is written. A mock provider and a replay run still produce their normal results.

**Acceptance Scenarios**:

1. **Given** `MG_NO_LIVE_CALLS=1` and a Claude Code program that is not a planted stand-in, **When** a send, a usage
   reading or a version probe is asked for, **Then** it is refused with `provider.live_refused`, no process starts, and
   one refusal line is logged.
2. **Given** `MG_NO_LIVE_CALLS=1`, **When** a Claude API request, a compatible HTTPS request or a local LM Studio
   request (any loopback port not registered as a planted stand-in) is asked for, **Then** it is refused with
   `provider.live_refused` before any connection object exists, and one refusal line is logged.
3. **Given** `MG_NO_LIVE_CALLS=1`, **When** the mock provider or a replay route is used, **Then** it works as before.
4. **Given** a refusal, **When** the caller reports it, **Then** the person sees the refusal; nothing switches to another
   provider or to offline generation silently.

---

### User Story 2 - Every test runs under the guard (Priority: P1)

Every registered CTest test runs with `MG_NO_LIVE_CALLS=1`, set by one central mechanism, so a test can never reach a
real model even on a machine where Claude Code is signed in or LM Studio is running. A governance check fails when any
test lacks the setting. Tests that use planted stand-ins - the in-test loopback mock servers and the fake Claude Code
program built into the test runners - keep passing.

**Why this priority**: tests are the most frequent automated runs; one mis-pointed test could repeat the incident.

**Independent Test**: list the configured tests and check every one carries the setting; plant a listing with one test
without it and confirm the check fails and names it.

**Acceptance Scenarios**:

1. **Given** the configured suite, **When** the governance check runs, **Then** it reports every test carries
   `MG_NO_LIVE_CALLS=1` and passes.
2. **Given** a planted listing with one test lacking the setting (or setting another value), **When** the check runs,
   **Then** it fails and names that test.
3. **Given** a test that talks to its own loopback mock server or to the fake Claude Code program, **When** it runs
   under the guard, **Then** it passes as before.

---

### User Story 3 - The usage reader cannot be turned into a prompt (Priority: P1)

The usage reader only ever starts Claude Code with the literal `/usage` report argument, given as one item of an
argument list (never a command line handed to a shell). If the argument list it would use carries anything else in
the prompt position - for example a path-shaped value such as `C:/Program Files/Git/usage` - it refuses and starts
nothing.

**Why this priority**: this is the exact failure of the incident.

**Independent Test**: give the reader's argument check a planted path-shaped prompt argument; it refuses with no launch.
The normal arguments pass the check.

**Acceptance Scenarios**:

1. **Given** the reader's normal arguments, **When** checked, **Then** they pass (the prompt argument is exactly `/usage`).
2. **Given** a planted argument list whose prompt is a path ending in `usage`, **When** the reader would start, **Then**
   it refuses with `cli.usage.bad_argument`, starts nothing and logs the refusal in the usage log.

---

### User Story 4 - Consented runs are unchanged (Priority: P2)

With the variable unset, a consented factory or experiment run behaves exactly as before: the same number of sends and
the same records.

**Why this priority**: the guard must not change the real runs the owner approves.

**Independent Test**: run the same mock-route factory batch with the variable unset and set; unset gives the same send
count and records as before this feature; set refuses at the first live step (mock routes still run).

**Acceptance Scenarios**:

1. **Given** the variable unset and a planted fake run, **When** the factory batch runs, **Then** its send count and
   records equal those of the same run with the guard code absent (the fake marker plays no role when unset).
2. **Given** the variable set and a non-stand-in program, **When** the same batch starts, **Then** it stops with
   `provider.live_refused` before any send and says so.

### Edge Cases

- `MG_NO_LIVE_CALLS` set to a value other than `1` (e.g. `0`, empty): treated as unset - only `1` turns the guard on, so
  a test asking for the unset behaviour can say so plainly; the governance check accepts only the exact `1`.
- A loopback port registered as a planted stand-in but with nothing listening: the request proceeds and fails as a
  refused connection, exactly as without the guard (a planted dead port is a stand-in too).
- A host name that resolves to a loopback address: treated by its name; only loopback literals and `localhost` with a
  registered port count as stand-ins.
- A program file that cannot be read: refused as before (`cli.binary_unreadable`); nothing starts either way.
- A copy of the fake test program under another name (e.g. `claude.exe`): still a planted stand-in, because the marker
  is inside the file.
- A refusal inside a factory batch: the batch stops that cell as a refusal and does not retry on another provider.
- The variable changed while a program runs: each launch or request reads it at that moment.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `MG_NO_LIVE_CALLS=1`, the Claude Code program launcher (sends, the factory and studio usage reader,
  the program version probe, and the paid-run tool-bridge client's own program start) MUST refuse before starting any process unless the program file is a planted stand-in,
  with failure code `provider.live_refused`.
- **FR-002**: With `MG_NO_LIVE_CALLS=1`, the provider transport (Claude API, compatible HTTPS, local LM Studio HTTP,
  local model listing and detection) MUST refuse before any name lookup or connection object unless the target is a
  planted stand-in, with failure code `provider.live_refused`. Requests the networking policy already refuses keep their
  existing refusal codes.
- **FR-003**: A planted stand-in is (a) a program file that contains the planted stand-in marker (the test runners carry
  it; Claude Code never does), or (b) a loopback target (a loopback address literal or `localhost`) whose port is listed
  in `MG_PLANTED_STAND_IN_PORTS` (comma-separated). The in-test mock server helper registers its own port when it
  starts listening; a test may register a port it plants by hand. A program that its caller merely declares to be a fake is not a
  stand-in without the marker.
- **FR-004**: Every refusal MUST write one line to the standard error stream: the code, the route (`claude_cli`,
  `claude_api`, `compatible_https`, `local_http`), the target (program file name, or host and port) and the reason; it
  never contains prompt text, keys or environment values. The usage reader also records the refusal in its usage log.
- **FR-005**: A refusal MUST reach the caller as a failure (never a silent success, never a switch to another provider
  or to offline generation).
- **FR-006**: Mock providers, replay routes and planted stand-ins MUST work unchanged under the guard.
- **FR-007**: Every test registered with CTest MUST carry `MG_NO_LIVE_CALLS=1` in its environment, set by one central
  step that runs after all tests are registered.
- **FR-008**: A governance check (`governance.no_live_calls_env`) MUST read the configured test listing and fail, naming
  the test, when any test lacks `MG_NO_LIVE_CALLS=1` (absent, or another value). It has no exception list. It proves
  itself on a planted listing with one unguarded test. Planted stand-ins are recognised by the guard itself (FR-003), so no test needs an
  exemption.
- **FR-009**: The usage reader MUST check its argument list before starting: the prompt argument (the item after `-p`)
  MUST be exactly `/usage` and appear once; any other value refuses with `cli.usage.bad_argument` and starts nothing.
  The program is always started from an argument list, never through a shell or a single command string.
- **FR-010**: With the variable unset (or not `1`), every route MUST behave exactly as before: no change in sends,
  records, consent or credential handling. A test of the off setting turns the switch off inside its own process for that case.
- **FR-011**: The guard's rule (when the guard is on, what a stand-in is, the refusal text) MUST live in the Qt-free core
  so every front end uses one rule; the core still links no Qt.

- **FR-012**: Providers built by the provider factory MUST be covered by the transport and launcher rule; no live
  provider has a path around them.

### Key Entities

- **Live-call switch**: the environment variable `MG_NO_LIVE_CALLS`; on only when exactly `1`.
- **Planted stand-in**: a test program carrying the marker, or a registered loopback port.
- **Refusal**: code `provider.live_refused`, route, target, reason; one log line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the switch on, 4 of 4 live routes (Claude Code program incl. usage reader and version probe, Claude
  API, compatible HTTPS, local LM Studio) refuse with `provider.live_refused` and start 0 processes and 0 connections.
- **SC-002**: 100% of configured tests carry the switch; the governance check fails on a planted listing with 1
  unguarded test.
- **SC-003**: A planted path-shaped prompt argument to the usage reader starts 0 processes.
- **SC-004**: With the switch off, a mock factory batch gives the same send count and records as before the change.
- **SC-005**: The existing provider, CLI, factory, keys and spend-safety tests pass under the switch.

## Assumptions

- Real Claude Code never contains the planted marker; the marker is only compiled into the test runners.
- Loopback ports registered by tests are ephemeral ports of their own mock servers; LM Studio's port is never registered
  by a test except to plant a stand-in.
- `--version` on Claude Code is not a model call, but it starts the real program, so it is guarded too (conservative).
- The paid-run client and the studio use the same launcher and transport, so they are covered without their own check.
- Out of scope: consent and credential logic, CHART, the composer session (`src/gui/composer_session.*`).
