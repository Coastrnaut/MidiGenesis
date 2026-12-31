# Feature Specification: Clear key problems, error remedies and a setup summary before connecting (MG-1303)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1303-mg-1303-privacy-provider-provider-keys-and-connection-musician-prese`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1303 (source CAP-0017; units P-E-0006, codex-wave-010:182, CX008-0233; actor musician; no predecessors;
nearest MG-586, MG-171, MG-990), started under owner decisions 311 and 323. AC-1: a key without model access shows a
key problem: the dialog stays open and there is no connection-failed announcement. AC-2: the provider error notice
shows a remedy per error type: 402 shows the billing remedy, 529 the overload remedy. AC-3: the target workspace and the
command are shown before a connection is enabled.

Name note: AC-3's source units are not in the repository; this spec reads "connection" as the studio's opt-in Claude
Code (subscription) route (MG-3588), the one connection whose enabling starts a local program in a folder, and "target
workspace" as that folder. Shared with: MG-1301 (key source rule), MG-1302 (session-only key: its storage failure is
treated here as a key-custody problem that keeps the dialog open), MG-1300 (passed; key-format guard, unchanged).

## Background

The connect dialog (MG-587) checks a pasted key by listing the models. A key that lists no models, or has no permission
to list them, is a key problem the musician fixes in the Claude Console; today the studio has no rule that separates such
a key problem from a broken connection in one case: a key without any model counts as "could not be reached", and the dialog closes.
Provider failures during work carry a typed kind (402 billing, 529 overloaded and others) and a fixed advice text
exists since MG-172, but no window shows it. Turning on the Claude Code route starts a local
program with fixed flags in a work folder; the musician turns it on without being shown where it will run and what will
be started.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Which connection does "show target workspace and command before connecting" mean? → A: The opt-in Claude Code
  (subscription) route, whose enabling starts a local program in a work folder; "target workspace" is that work folder
  (the parent of each call's cell folder). Reversible: if the source units name another connection, the same summary
  rule is applied there under a new id.
- Q: Does the new notice replace the existing advice texts? → A: No. The notice reuses the existing per-kind advice
  for every kind except billing and overload, which get the specific remedies of AC-2; the existing advice function and
  its callers are unchanged.
- Q: Which failures get the billing remedy? → A: Every spend-limit failure (HTTP 402, or a stream `billing_error`);
  key-ring cap stops (`keyring.*` codes) keep their own key-ring notices.
- Q: What is the summary's fingerprint? → A: The SHA-256 of the summary's canonical text (folder, program, version and
  arguments, one per line); only the fingerprint and the time are recorded, never the text of a prompt.
- Q: Where is the confirmation kept? → A: In the route's own settings beside the other route settings, and as a line in
  the route's settings log; a missing confirmation on a route that is already on counts as the old route.

### Session 2026-12-31

Read at db1604be05 for what main already does; writer's defaults, reversible, no question was put to a person.

- Q: Is the rule library of `a7bff0bbbc` (connectPresentation, providerErrorNotice) taken over? → A: No. The dialog already keeps itself open for key problems and the advice text for each kind exists;
  a second set of rules beside them would have no caller. What was wrong or missing is mended where the person meets it.
- Q: Does the dialog stay open after a network failure? → A: No, as today (MG-585, MG-828): it closes, the start screen says once that Claude could not be reached, and offline work is offered. This replaces the first form of
  User Story 1, scenario 3, and of FR-003.
- Q: Which windows show the remedy? → A: The AI verbs tab (Claude API; for Claude Code only the overload), the check in the AI settings and the plan of Compose with Claude. A usage limit of the subscription keeps its own words, because it is no bill. The billing advice of the existing function now names the credit too; this replaces "unchanged" in the answer of 2026-12-22.
- Q: How is the summary confirmed? → A: Under the box in the AI settings, with a button of its own; no extra window. The box stays empty until the button is pressed.
- Q: Without a program? → A: The studio looks for it first, as today after the tick. Without one the route can't be turned on.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A key without model access is a key problem, not a failed connection (Priority: P1)

The musician pastes a key that works but has no access to any Claude model (or no permission to list them). The
connect dialog stays open, says the key has no model access and what to check, and the studio does not announce
"connection failed" or switch to the offline fallback announcement.

**Why this priority**: AC-1; a false "connection failed" sends the musician to check the network instead of the key.

**Independent Test**: planted model lists for "no models" and "no access" in the studio window; the dialog stays open, names the key problem and there are 0 announcements; a planted network failure gives one.

**Acceptance Scenarios**:

1. **Given** a key whose model list is empty, **When** the check finishes, **Then** the dialog stays open with the
   "no model access" key problem and the connection status receives no failure.
2. **Given** a key refused with "no permission" (403), **When** the check finishes, **Then** the same key-problem
   presentation applies.
3. **Given** a network failure or a provider outage during the check, **When** it finishes, **Then** the studio says once that Claude could not be reached and offers to work offline, as today.
4. **Given** the open dialog after 1 or 2, **When** the musician enters another key that works, **Then** it connects there.

---

### User Story 2 - Each provider error shows its own remedy (Priority: P1)

During work a request fails. The notice names the error and gives the remedy for its type: for 402 (billing), add
credit or check billing in the Claude Console; for 529 (overloaded), wait and try again later or work offline, and
MidiGenesis does not resend by itself.

**Why this priority**: AC-2; one generic "error" text leaves the musician guessing.

**Independent Test**: planted failures with HTTP 402, 529 and 500 in the AI verbs tab; 402 and 529 each show their own remedy, 500 none; one request each.

**Acceptance Scenarios**:

1. **Given** a 402 billing failure, **When** it is shown, **Then** the text tells the musician to add credit or raise the limit and that nothing is resent by itself.
2. **Given** a 529 overload, **When** it is shown, **Then** the text says to try again later or use the offline engines and that nothing is resent by itself.
3. **Given** any other kind, **When** it is shown, **Then** the text is as today.

---

### User Story 3 - See where and what will run before turning on Claude Code (Priority: P2)

The musician opens the Claude Code (subscription) settings and turns the route on. Before it is on, the studio shows
the folder the program will run in, the program path and version, and the exact command line it starts (with the
prompt shown as a placeholder). Only after the musician confirms that summary is the route turned on.

**Why this priority**: AC-3.

**Independent Test**: a fake Claude Code program; turning the route on without confirming the shown summary is refused;
confirming the summary turns it on; a changed program or folder needs a new confirmation.

**Acceptance Scenarios**:

1. **Given** the route is off, **When** the musician asks to turn it on, **Then** the summary lists the work folder,
   the program and version, and the exact arguments, and the route is still off.
2. **Given** the shown summary, **When** the musician confirms it, **Then** the route turns on and the confirmation is
   recorded with the summary's fingerprint and time.
3. **Given** a shown summary that is old by now (program, version, folder or flags changed since), **When** the route
   is turned on, **Then** it is refused with `cli.route.setup_not_shown` and the new summary is shown.
4. **Given** a route already on in stored settings (before this feature), **When** the studio opens, **Then** it stays
   on (old route); the summary is required only for turning it on again.

### Edge Cases

- Key format refusals, invalid keys, a pinned model that is unavailable, "no Opus" offers and a missing consent
  confirmation (nothing was sent) are key-step problems too (dialog open, no connection failure); a cancelled check
  closes nothing and announces nothing.
- A key that cannot be kept in the secure store (MG-1300/MG-1302) keeps the dialog open as a key-custody problem.
- A 402 or 529 reported by the Claude Code route uses the same notice rule.
- The summary never contains a prompt, key, account e-mail or environment variable value; the placeholder `<prompt>`
  stands for the standard input text.
- The Claude Code program is not found: the settings say so and the route cannot be turned on.
- Tests use mock model lists, planted failures and a fake Claude Code program only; nothing contacts a provider.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: "No models" and "no access" MUST count as problems of the key, in the connect dialog and in the key test of the AI settings.
- **FR-002**: For key and key-custody problems the dialog MUST stay open and no failure is passed to the connection
  status (no "connection failed" or offline-fallback announcement).
- **FR-003**: Connection problems and Cancel MUST go on as today.
- **FR-004**: A shown provider failure MUST end with the billing remedy for every spend refusal (402, billing error) and with the overload remedy for 529. The program's own cap stops (`keyring.*`) and every other kind keep today's words. Records keep the provider's message alone.
- **FR-005**: Both remedy texts MUST say that nothing is resent by itself, and MUST NOT contain key, prompt or response text.
- **FR-006**: Turning the Claude Code route on in the studio MUST require that the musician confirmed the current setup summary
  (work folder, program path and version, exact arguments); otherwise it is refused with `cli.route.setup_not_shown`.
- **FR-007**: The confirmation MUST be recorded with the summary's fingerprint (SHA-256 of its canonical text) and time
  in the route's settings and settings log;
  any change to the summarised items makes the old confirmation invalid.
- **FR-008**: A route already on in stored settings MUST stay on (old route); turning it off never needs a summary.
- **FR-009**: Nothing in this feature sends a request or starts the program; the summary is computed locally.

### Key Entities

- **Setup summary**: work folder, program path, program version, argument list with `<rules>` for the system prompt and `<text>` for the standard input,
  fingerprint; confirmation = fingerprint + time.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For planted "no models" and "no access" results, the dialog stays open and 0 connection-failure
  announcements are made, in 100% of runs.
- **SC-002**: 402 shows the billing remedy and 529 the overload remedy in 100% of runs; no other kind shows either.
- **SC-003**: Turning the route on without confirming the current summary is refused in 100% of planted attempts; with
  the confirmation it succeeds.

## Traceability

- AC-1 → User Story 1, FR-001..FR-003, SC-001. AC-2 → User Story 2, FR-004, FR-005, SC-002. AC-3 → User Story 3,
  FR-006..FR-009, SC-003.
- Failure plants: "no models" counted as unreachable (AC-1), one text for 402 and 529 (AC-2) and a box that turns the route on at once (AC-3) must each fail their test.

## Assumptions

- Tests set the route on with the route's own `choose(true)`; the studio has only the button.
- The Claude Code route is the reading of "connection" in AC-3 (see the name note); the MCP host setup text (MG-198) is
  already shown before anything is enabled and is out of scope.
