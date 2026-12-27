# Feature Specification: Refused words show the word, the rule, a hint and the valid values (MG-3002)

**Feature Branch**: `feat/spec-ahead-8`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3002, capability cli-mcp / mgl-lint (scheduling group R7-G054). AC-1: "invalid phrase, rule, hint and
valid values shown"; a planted run where it does not must be rejected.

## Context

When the plan check refuses a word because it is not one of a fixed set, the person (or AI planner) needs four things
on one line: the word they wrote, the rule that refused it (its diagnostic code), a hint, and the values that would be
accepted. Observed on a read-only build drop of main:

| Refused word | Today | Missing |
|--------------|-------|---------|
| `CADENCE AUTENTIC` | `error mgl.parse.bad_enum: unknown cadence 'autentic' (hint: use AUTHENTIC, HALF, PLAGAL or DECEPTIVE)` | the word as written (shown lowercased) |
| `VOICING WIDE` | `unknown voicing 'wide' (hint: use CLOSE, OPEN, DROP2, DROP3 or SPREAD)` | the word as written |
| `ROLE LEADD` | `error mgl.sem.unknown_role: unknown track role 'leadd' (hint: roles: drums, bass, ...)` | nothing beyond the case of the word (see Assumptions) |
| `INSTRUMENT PIANO` | `error mgl.arr.unknown_instrument: unknown instrument 'PIANO' (hint: use an instrument from the built-in catalog, e.g. electric_bass, synth_pad, strings)` | the valid values (three examples only; no command lists instruments) |

The same enum check covers voicing, cadence, articulation, CLEAR target, transform and development words.

**Smallest testable reading of AC-1** ("invalid phrase" read as the refused word as written): for every refused word
of the kinds above, the output line shows the word exactly as written in a text plan, the diagnostic code, a hint, and
the full list of accepted values, or, where a near value exists and a machine fix is offered, that value.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the documented default, recorded as a reversible lead decision.

- Q: In what form are the instrument names listed? → A: `instruments: <name>, <name>, ...` in catalog order, the same
  form as the role hint (`roles: ...`), when no near name exists. When one exists the hint stays exactly
  `did you mean <name>?`: the offered machine fix reads that exact form, and the suggested name is itself a valid value
  (found while planning against the code; recorded here so the spec and plan agree).
- Q: Do the MCP tool and JSON outputs get the new wording too? → A: Yes; they carry the same diagnostics, so the message
  and hint text change there as well, with no change to their fields.
- Q: Must the longer hint stay within the diagnostic length bound? → A: Yes; the whole hint stays under the existing
  1,024-byte bound for a diagnostic text, so nothing is cut.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The refused word and every accepted value on one line (Priority: P1)

A planner writes `INSTRUMENT PIANO` and learns from one line which instruments exist.

**Why this priority**: the instrument case is the one place where the accepted values are not shown today; a guess
costs a repair turn.

**Independent Test**: validate a plan with an unknown instrument far from every name (the line lists every built-in
instrument name) and one near a name (the hint is `did you mean <name>?`, unchanged, and the offered fix still works).

**Acceptance Scenarios**:

1. **Given** `INSTRUMENT PIANO`, **When** the plan is validated, **Then** the line shows `'PIANO'`,
   `mgl.arr.unknown_instrument`, and a hint listing every built-in instrument name.
2. **Given** `INSTRUMENT synth_pd`, **When** validated, **Then** the hint is exactly `did you mean synth_pad?` and the
   offered fix replaces the word with `synth_pad`.

---

### User Story 2 - The word as written (Priority: P2)

A planner writes `CADENCE AUTENTIC` and sees `'AUTENTIC'`, the spelling they can search for in their plan.

**Why this priority**: the lowercased word is harder to find in an uppercase plan.

**Independent Test**: validate one plan per enum kind with an uppercase wrong word; each message quotes it in upper case.

**Acceptance Scenarios**:

1. **Given** `CADENCE AUTENTIC`, **When** validated, **Then** the message is `unknown cadence 'AUTENTIC'` and the hint
   is unchanged.
2. **Given** `VOICING Wide`, **When** validated, **Then** the message quotes `'Wide'`.

---

### User Story 3 - A line without the accepted values is caught (Priority: P1)

A maintainer who later shortens a hint learns at once that the accepted values went missing.

**Why this priority**: the ledger asks for a planted run that the test rejects.

**Independent Test**: the test's checker reads a planted output line for an unknown instrument whose hint names only
examples and rejects it.

**Acceptance Scenarios**:

1. **Given** the planted line `unknown instrument 'PIANO' (hint: use an instrument from the built-in catalog, e.g.
   electric_bass, synth_pad, strings)`, **When** the checker reads it, **Then** it is rejected as missing valid values.
2. **Given** a planted line `unknown cadence 'autentic'` for a plan that wrote `AUTENTIC`, **When** checked, **Then** it
   is rejected as not quoting the word as written.

### Edge Cases

- A JSON plan already quotes its string value as given; no change.
- A token that is not a word at all (`invalid value '...'`, "use a lowercase or uppercase identifier") is not a refused
  value of a set; unchanged.
- The track role stays quoted in lower case; the hint lists every role, so the line still shows word, rule, hint and
  values (see Assumptions).
- The instrument list is the built-in catalog in its own order; names not offered for generation are not listed.
- `mgl.arr.unknown_instrument` raised again during compile ("validate the plan first") is an internal safety line,
  unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the check's existing nearest-name rule finds no near name, the `mgl.arr.unknown_instrument` hint
  MUST read `instruments: <name>, <name>, ...` with every built-in instrument name in catalog order, under the 1,024-byte
  diagnostic text bound. When it finds one, the hint MUST stay exactly `did you mean <name>?` (the suggested valid value,
  in the form the offered fix reads).
- **FR-002**: Every `mgl.parse.bad_enum` message for a word outside its set (voicing, cadence, articulation, CLEAR
  target, transform, development) MUST quote the word exactly as written; the hints stay as they are.
- **FR-003**: The valid values shown MUST be exactly the values the check accepts, taken from the same list.
- **FR-004**: The codes, severities, paths, locations, exit codes and output shapes (CLI text and JSON, MCP) MUST stay as
  they are; only the message word and the instrument hint text change, in every output that carries them.
- **FR-005**: A test MUST check, over planted plans with one refused word of each kind (enum words in plans that fail to
  parse; the role and the instrument in plans that parse, because a parse error stops the later checks), that each line
  shows the word as written, the code, a hint and the accepted values, and MUST reject the two planted lines of US3.

### Key Entities

- **Refused word**: a word outside a fixed set, with its kind, as written in the plan.
- **Accepted values**: the set the check accepts for that kind, in its own order.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Over the planted plans with 8 refused words (one per enum kind, a role, an instrument far from every name), 8 of 8 lines show
  the word as written (role in lower case), the code, a hint and the full accepted values.
- **SC-002**: Both planted lines of US3 are rejected.
- **SC-003**: No diagnostic code, severity or exit code changes for any committed fixture (the registry and quality
  tests pass unchanged).

## Assumptions

- "Invalid phrase" means the refused word as written; a longer phrase (a whole statement) is out of scope.
- The role keeps its lower-case quote (the check's canonical spelling of roles); the line already shows the rule, the
  hint and every role, so the word is still recognisable. Changing it is left to a later id if asked.
- The new wording reaches repair turns as diagnostic content only; no prompt template changes, so no research ruling.
- No MGL grammar change, no metric row, no CHART change. Offline; no provider call.

## Notes

- Dependencies: none. Shared files: the MGL parser (MG-2348 hints, MG-1966), the arrangement check, the `mgl validate`
  CLI tests area (MG-3001, MG-3010).
- Rulings needed: none.
- Split: not needed (about 2 h).
