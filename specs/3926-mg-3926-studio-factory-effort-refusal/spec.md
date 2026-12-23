# Feature Specification: The studio's factory views refuse an effort the CLI cannot take (MG-3926)

**Feature Branch**: `feat/reproduce-and-studio-effort`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Lead brief after MG-3915: the studio's factory views (the factory ask view and the factory panel of the
studio window) build a Claude Code route for an arm without checking that the installed Claude Code lists the arm's
effort, so the studio can start a send that the factory host would refuse.

## Background

MG-3915 made the factory pass an arm's planned effort to Claude Code, and refuse before any send when Claude Code's
`--help` does not list it. The studio has two other places that prepare a factory send through Claude Code. They do not
check, so the person can be shown a ready send that does not carry the planned effort. MG-3913/3914 change the same
views and are merged first.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended default (reversible lead decision), recorded here.

- Q: When the arm names no effort and `--help` could not be read, do the views refuse? → A: No; as in the factory
  host (MG-3915), only an arm that names an effort needs `--help` for the effort. Since MG-4116: an empty effort is never refused for the effort; a needed isolation flag that cannot be confirmed still refuses with cli.flags_missing (MG-4116).
- Q: Where is the refusal shown? → A: As the route's error, the same way the views already show any route refusal; no
  new dialog.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The studio refuses as the factory does (Priority: P1)

A person runs a factory batch from the studio with Claude Code chosen; the arm names an effort.

**Independent Test**: plant a Claude Code program description (the fake CLI only), resolve the route in both views,
and count the attempts written.

**Acceptance Scenarios**:

1. **Given** Claude Code's `--help` could not be read and no earlier help of this program is stored, **When** either view prepares the route for an arm with an
   effort, **Then** it refuses with code `factory.cli_effort_unavailable` and the factory's wording, saying nothing was
   sent, and no attempt is written.
2. **Given** `--help` does not list `--effort`, **Then** the same refusal.
3. **Given** `--help` lists `--effort` but not the arm's level, **Then** the same refusal.
4. **Given** `--help` lists the arm's level, **Then** both views prepare the route as before.
5. **Given** the arm names no effort, **Then** both views behave as before: an empty effort is never refused for the effort; a needed isolation flag that cannot be confirmed still refuses with cli.flags_missing (MG-4116).

### Edge Cases

- The refusal text in the studio is byte-equal to the factory host's for the same program and effort.
- The API and offline routes are not affected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Both studio views refuse before any send when the arm names an effort that Claude Code's `--help` does
  not show it can take (help unread, no `--effort`, or level not listed).
- **FR-002**: The refusal uses the code `factory.cli_effort_unavailable` and the same message as the factory host.
- **FR-003**: The decision and message come from one shared rule used by the factory host and both views; no copy.
- **FR-004**: With no effort named, or a listed level, nothing changes.
- **FR-005**: A refused arm writes no attempt and sends nothing; no automatic resend, no switch to another route.

## Success Criteria *(mandatory)*

- **SC-001**: In all 3 refusal cases, both views refuse with the same code and message as the factory, and 0 attempts
  are written.
- **SC-002**: In both pass cases, both views prepare the route.
- **SC-003**: The factory's own effort tests still pass unchanged.

## Assumptions

- Only the fake Claude Code is used in tests; no live call and no spend.
- The program description the views use is the one the studio's Claude Code connection already holds.
