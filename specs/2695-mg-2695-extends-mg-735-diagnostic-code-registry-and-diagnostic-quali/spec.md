# Feature Specification: Diagnostic messages name the offending text (extends MG-735)

**Feature Branch**: `feat/r7-g047-mgl`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-2695, a rule-8 addition to the passed MG-735 (diagnostic code registry and diagnostic-quality census).
Source R8-422 (RR11-0036 "KEY D_NOSUCHMODE yields a message containing NOSUCHMODE"; IDEA-3883 "make messages name the
offending text where census Q3 is 0 or low"; IDEA-3885 "mgl.compile.no_effect registered but never emitted"). Ledger
acceptance AC-1..AC-3 are built here; AC-4..AC-6 are covered notes of the full review and need no new behaviour.

## Clarifications

### Session 2026-12-22

- Q: May the MG-735 census seed table (values or expected offending text) be changed to reach Q3 1.000? → A: No (recommended): only messages change; the seeds stay as MG-735 left them, so the measurement is not bent to the result.
- Q: For a JSON plan, what does "as written" mean for an unknown scale? → A: The JSON string value exactly as given (JSON has no lowercasing); for the text form, the key in its text spelling as `mgl format` writes it (mode upper-cased), which equals the source for upper-case input such as `KEY D_NOSUCHMODE` (aligned in analyze, I1).
- Q: Is the duplicate `mgl.arr.too_many_tracks` diagnostic (validate and compile both report it) removed here? → A: No: the count of diagnostics stays unchanged (FR-003); only the message text changes, so every copy carries the new text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An unknown key mode is named as written (Priority: P1)

A musician writes `KEY D_NOSUCHMODE` and runs `mgl validate`. Today the error says `unknown scale 'nosuchmode'`: the
mode is lowercased and the key as written is not shown, so a search of the plan for the quoted text finds nothing.

**Why this priority**: it is the ledger's AC-1 and the reported case (RR11-0036).

**Independent Test**: validate a plan with `KEY D_NOSUCHMODE`; the `mgl.sem.unknown_scale` message contains
`NOSUCHMODE` and `D_NOSUCHMODE`; exit code, code, locator and hint are unchanged.

**Acceptance Scenarios**:

1. **Given** a plan with `KEY D_NOSUCHMODE`, **When** the musician runs `mgl validate`, **Then** the output shows
   `mgl.sem.unknown_scale` with a message naming the mode `NOSUCHMODE` as written and the key `D_NOSUCHMODE`.
2. **Given** a plan with `KEY D_DORIAAN`, **When** the musician asks for fix-its, **Then** the offered fix still
   replaces the mode with the suggested scale, exactly as before the message change.

---

### User Story 2 - Low-quality messages name the offending text (Priority: P1)

The MG-735 census scores whether each error message names the offending token or value (Q3). Thirteen error codes
score 0 or low today: `mgl.harm.cadence_mismatch`, `mgl.jsonschema.const`, `mgl.jsonschema.enum`,
`mgl.jsonschema.pattern`, `mgl.lex.invalid_escape`, `mgl.lex.non_ascii`, `mgl.lex.unterminated_string`,
`mgl.lex.word_too_long`, `mgl.parse.bad_enum` (0.24), `mgl.sem.unknown_scale`, `mgl.time.ppq_indivisible`,
`mgl.tx.schema.version` and `mgl.arr.too_many_tracks`. Each message gains the offending text, so a reader can find the
fault in the plan without decoding the locator.

**Why this priority**: it is the ledger's AC-2.

**Independent Test**: regenerate the census; each of the thirteen codes scores Q3 1.000 (25/25 or all scored
variants), and Q1, Q2 and Q4 of every code are unchanged.

**Acceptance Scenarios**:

1. **Given** each census seed of a listed code, **When** the census runs, **Then** the first diagnostic of that code
   contains the seeded offending text.
2. **Given** a plan whose listed message was reverted to its MG-735 wording (planted fault), **When** the feature test
   runs, **Then** it fails and names the code.

---

### User Story 3 - The no-effect compile warning is really emitted (Priority: P2)

IDEA-3885 found `mgl.compile.no_effect` registered but never emitted. MG-1401 has since emitted it. This story proves
it with a named test so the claim stays true.

**Why this priority**: it is the ledger's AC-3, already met; only the proof is new.

**Independent Test**: validate the census seed plan (an `arp_up` track that FOLLOWs a bass track); the output carries
`mgl.compile.no_effect`.

**Acceptance Scenarios**:

1. **Given** a plan in which a FOLLOW directive cannot change the engine output, **When** it is validated, **Then** a
   `mgl.compile.no_effect` warning is reported.

### Edge Cases

- A word over the length limit can be very long: the message quotes at most 256 characters of it and ends the quote
  with `...` when it is longer.
- A non-ASCII character outside a string is quoted as written (valid UTF-8) together with its code point `U+XXXX`.
- An unterminated string is quoted up to 64 characters of its source text.
- A JSON plan (no source token) names the value at the pointer: for `const`, `enum` and `pattern` the message
  quotes the offending JSON value (its JSON text, at most 64 bytes, then `...`).
- `too_many_tracks` keeps one diagnostic at the first track without a channel and names every track left without a
  channel (up to 8 names, then a count of the rest).
- Codes, severities, stages, locators and hints never change; only message text does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mgl.sem.unknown_scale` from a KEY statement MUST quote the stored scale and name the whole key in its
  text spelling (`in KEY D_NOSUCHMODE`); from a SCALE statement or MODULATE it MUST name `SCALE X` / `MODULATE T_X` the same way.
- **FR-002**: Each of the thirteen listed error codes MUST name its offending token or value in the message, so the
  census scores Q3 1.000 for it.
- **FR-003**: Diagnostic codes MUST NOT be renamed, removed or reused; severity, stage, locator (line, column, path)
  and hint of every diagnostic MUST stay unchanged.
- **FR-004**: The unknown-scale fix-it MUST read the scale from the new message and offer the same replacement as
  before for every case it fixed before.
- **FR-005**: The census table golden and the diagnostic registry golden (with its manifest digest) MUST be regenerated
  with the one documented command each, and the change MUST be limited to message templates and Q3 rows.
- **FR-006**: Existing MGL files, the corpus and formatter output MUST stay byte-identical.
- **FR-007**: Tests `backlog.r8_422.ac01`, `backlog.r8_422.ac02` and `backlog.r8_422.ac03` MUST exist, pass, and each
  MUST detect its planted fault (reverted message, reverted message, removed emission).

### Key Entities

- **Diagnostic**: code, severity, message, hint, location, path; only the message changes here.
- **Census row**: per-code Q1..Q4 rates with Wilson intervals (MG-735).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The thirteen listed codes score Q3 1.000 in the regenerated census (today 0.000, or 0.240 for bad_enum).
- **SC-002**: The census all-errors Q3 rate rises from 0.856 (1751/2045); Q1, Q2 and Q4 rates of every code are
  unchanged.
- **SC-003**: The three feature tests pass and each catches its planted fault (3 of 3).
- **SC-004**: The existing fix-it, census, registry and MGL corpus tests pass unchanged apart from the two named
  goldens.

## Assumptions

- The census seed table (MG-735) is not changed; the messages are improved to meet it.
- The 256-character cap for long words and 64-character cap for unterminated strings are documented defaults.
- AC-4..AC-6 of the ledger row are covered notes (RR10-0027, eng-e1-remainder-receipts:157, R-IDEA-31949) and are
  not built here.
- Qt-free mg_core; offline; no provider calls.
