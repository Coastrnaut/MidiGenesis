# Feature Specification: JSON precision, UTF-8 check and deterministic ordering

**Feature Branch**: `round8/mg-1023-1027-errors-helpers` (group G6; spec folder `specs/1024-mg-1024-json-precision-utf8`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1024 (Round 8, handle F08-2, group G6, wave 1b). Plan entry "MG-1024 — F08-2" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F08-AC01 (JSON precision) and R8F08-AC05
(deterministic ordering) in `round8-master-plan.md` §6; decision rows B02, DM-030. Planning note
`F08-shared-utilities.md` on `round8/plan-f07-f08` (§2.2, §2.3 JSON, §3.3 JSON, §6, §9 Q3), folded in here.
Predecessors: MG-1023 (error registry and string helpers) and MG-1006 (caller map); implementation waits for both.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: In what form does a strict-mode error report where the problem is? → A: The message ends with
  ` at offset <N>`, where N is the zero-based byte offset of the start of the number literal or of the first byte of
  the bad UTF-8 sequence, matching the existing `json.trailing` message form.
- Q: Does the writer check UTF-8 of strings that were built in memory rather than parsed? → A: No. Serialization is
  unchanged in this feature; a writer-side check is part of the later strict-by-default decision (FR-011).
- Q: Does the existing unsigned-integer constructor assert or change behaviour above the signed maximum? → A: No. It
  is documented as in-range only and keeps today's behaviour in every build type; callers that can exceed the range
  move to the checked factory (listed in the plan from the MG-1006 caller map).

## User Scenarios & Testing *(mandatory)*

The users are developers and tools that read and write JSON records through the core JSON value (project files,
manifests, evidence records, MCP and CLI envelopes), and reviewers who need to trust that a number or string in a
record is exactly what was written.

### User Story 1 - Integers are exact or refused (Priority: P1)

A reader of a canonical record (a manifest, a ledger-like record, a count) needs an integer to be read exactly. Today
an integer literal larger than the 64-bit signed range is silently turned into a floating-point number (losing digits),
a 64-bit unsigned value above the signed maximum wraps to a negative number when it is stored, and reading a
fractional number as an integer silently drops the fraction.

**Why this priority**: R8F08-AC01 forbids silent truncation; counts, sizes and seeds are read as integers across the
product and the evidence tools.

**Independent Test**: parse hand-written number literals with the strict option and read them with the exact
accessor; compare each outcome (value or error code) with a hand-written table.

**Acceptance Scenarios**:

1. **Given** the literal `9223372036854775807`, **When** it is parsed (strict or default) and read exactly, **Then**
   the value is 9223372036854775807 as an integer.
2. **Given** `9223372036854775808` or `-9223372036854775809`, **When** parsed with the strict option, **Then** parsing
   fails with `json.int_range` and the message gives the byte offset; with the default options the result is the same
   as today (a floating-point value), so existing outputs do not change.
3. **Given** the value `1.5`, **When** it is read with the exact integer accessor, **Then** the result is an error
   `json.not_int`; the lenient accessor still returns 1 as today.
4. **Given** a string or null value, **When** read with the exact integer accessor, **Then** the result is an error
   `json.not_int`.
5. **Given** the unsigned value 2^63, **When** it is stored through the checked factory, **Then** the result is an
   error `json.int_range`; storing 2^63-1 gives the exact integer.

---

### User Story 2 - Strings are valid UTF-8 or refused (Priority: P1)

A reader of a canonical record needs every string to be valid UTF-8, so that a record written by one tool can be read
by another and printed without mojibake. Today raw bytes inside a JSON string are not checked: `C3 28`, an encoded
surrogate `ED A0 80` or an overlong form is accepted and written back unchanged.

**Why this priority**: R8F08-AC01 names malformed UTF-8 explicitly; one strict validator already exists (in the MGL
module) but the JSON reader does not use it.

**Independent Test**: parse hand-written byte strings with the strict option and compare with expected outcomes.

**Acceptance Scenarios**:

1. **Given** a JSON string containing bytes `C3 28`, **When** parsed with the strict option, **Then** parsing fails with
   `json.utf8` and the byte offset of the bad sequence.
2. **Given** a string containing `ED A0 80` (an encoded surrogate) or `C0 AF` (overlong), **When** parsed strictly,
   **Then** parsing fails with `json.utf8`.
3. **Given** a string containing valid multi-byte text (`C3 A9`, `F0 9F 8E B5`), **When** parsed strictly, **Then** it
   is accepted and written back byte-identically.
4. **Given** the same invalid bytes, **When** parsed with the default options, **Then** the behaviour is unchanged from
   today (accepted).
5. **Given** the strict validator, **When** the MGL module validates text, **Then** it uses the same one validator and
   its results on the existing MGL fixtures are unchanged.

---

### User Story 3 - Serialization order is stable (Priority: P2)

A tool that writes a record twice, or builds it in a different order, must produce the same bytes, so hashes of
records are stable (R8F08-AC05). Object keys are written in one canonical order; arrays keep their order because their
order carries meaning (events, steps).

**Why this priority**: it is true today but not proven by a dedicated test; AC05 needs that proof.

**Independent Test**: build the same object from three insertion orders and compare the serialized bytes with one
hand-written expected string; serialize an array of events and compare its order.

**Acceptance Scenarios**:

1. **Given** an object with keys `b`, `a`, `c` built in three insertion orders, **When** serialized compactly and
   indented, **Then** each form is byte-identical across the three and equals the hand-written expected text.
2. **Given** an array `[3, 1, 2]` and an array of objects, **When** serialized, **Then** element order is unchanged.
3. **Given** a record serialized, parsed and serialized again, **When** compared, **Then** the bytes are identical.
4. **Given** a duplicate key `{"a":1,"a":2}`, **When** parsed, **Then** parsing fails with the existing
   `json.duplicate_key` (unchanged).

---

### User Story 4 - One Python-style float spelling (Priority: P3)

Tools that reproduce Python output print floats with Python's `repr` spelling. Several copies of that spelling exist;
each copy is a chance of a different byte. Where the core library is linked, one spelling should be used.

**Why this priority**: reduces drift risk; no output changes.

**Independent Test**: compare the canonical spelling on a hand list with hand-written expected strings, and compare
each forwarding copy with it on the same list.

**Acceptance Scenarios**:

1. **Given** the values 0.1, 1e16, 1e-5, 123456789.0, -0.0, 5e-324 and 1.7976931348623157e308, **When** spelled,
   **Then** the results are `0.1`, `1e+16`, `1e-05`, `123456789.0`, `-0.0`, `5e-324`, `1.7976931348623157e+308`.
2. **Given** the repository checker's two copies, **When** they are replaced by the canonical spelling, **Then** their
   outputs on the hand list (and on NaN and infinities, which keep their current spelling in each copy) are unchanged
   and their checks' results are unchanged.

### Edge Cases

- `-0` as an integer literal is the integer 0 (unchanged); `-0.0` stays a floating-point negative zero.
- An integer literal with an exponent (`1e3`) is a floating-point number, as today; the exact accessor refuses it
  (`json.not_int`) even when its value is integral, because the record wrote a float.
- A string containing `\u0000` written as an escape is valid; a raw control byte stays refused as today
  (`json.syntax`).
- A `\u` escape pair that forms a valid supplementary character is valid in both modes; an unpaired surrogate escape
  stays refused as today.
- The strict option does not change size, depth or element limits.
- Copies of the float spelling in the evidence tool (RC1 binary), the ledger tool (no core library, shared file order
  S2) and the independent statistics oracle are not changed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The JSON reader MUST offer a strict mode in which an integer literal (no fraction, no exponent) outside
  the signed 64-bit range is refused with `json.int_range` and its byte offset (message suffix ` at offset <N>`), instead of becoming a floating-point
  value.
- **FR-002**: The JSON reader MUST offer, in strict mode, a raw UTF-8 check of every string (keys and values) that
  refuses invalid sequences (bad continuation, overlong, encoded surrogates, code points above U+10FFFF, truncated
  sequences) with `json.utf8` and the byte offset of the first bad byte (message suffix ` at offset <N>`).
  Serialization of in-memory strings is not checked by this feature.
- **FR-003**: Strict mode MUST be selectable per call through the parse options (both checks off by default) and
  through one strict entry point that turns both on; the default parse behaviour MUST stay byte-for-byte the same as
  today.
- **FR-004**: The JSON value MUST offer an exact integer accessor that returns the integer for an integer value and an
  error `json.not_int` for any other type, including floating-point values with an integral value.
- **FR-005**: The JSON value MUST offer a checked way to store an unsigned 64-bit value that returns `json.int_range`
  above the signed maximum; the existing unsigned constructor keeps its in-range behaviour.
- **FR-006**: The codes `json.int_range`, `json.utf8` (already registered by MG-1023) and `json.not_int` (appended by
  this feature) MUST be in the error registry.
- **FR-007**: There MUST be one strict UTF-8 validator in the shared core text helpers; the MGL validator name MUST
  forward to it, and the strict JSON check MUST use it.
- **FR-008**: Serialization MUST write object keys in one canonical order independent of insertion order (ascending
  byte order of the UTF-8 key, as today), MUST keep
  array order, and repeat serialization MUST be byte-identical; a test MUST prove it for compact and indented forms.
- **FR-009**: Where the core library is linked, the Python-style float spelling MUST come from one canonical function;
  the repository checker copies forward to it only after a test shows identical output on the hand list; NaN and
  infinity handling stays in each caller.
- **FR-010**: No existing product output, fixture hash, test expectation or error code may change; existing JSON, MGL
  and repository-checker tests MUST pass unchanged.
- **FR-011**: Turning strict mode on by default, or for a named reader, is an intentional behaviour change and MUST NOT
  be done in this feature; the readers that would benefit are listed in the plan for a later PM decision.

### Key Entities

- **Parse options**: existing size, depth and element limits plus two new switches (integer range, UTF-8 check).
- **Exact integer result**: an integer or an error `json.not_int`.
- **Canonical float spelling**: Python `repr` of a finite double.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 11 hand-written fixtures of User Stories 1-2 (6 number cases: 9223372036854775807,
  9223372036854775808, -9223372036854775809, 1.5, a string or null, 2^63 through the checked factory; 5 string cases:
  C3 28, ED A0 80, C0 AF, C3 A9, F0 9F 8E B5) give the expected value or error code in strict mode, and the default
  mode result for each equals today's result.
- **SC-002**: 0 silent truncations in strict mode: every out-of-range integer and every fractional value read exactly
  is reported as an error.
- **SC-003**: Three insertion orders give 1 identical serialized form (compact and indented), equal to the hand-written
  text; arrays keep 100% of their order.
- **SC-004**: The canonical float spelling matches the 7 hand-written expected strings, and each forwarding copy
  matches it on all of them.
- **SC-005**: 0 existing JSON, MGL or repository-checker test expectations change, and fixture hashes are unchanged.

## Assumptions

- MG-1023's registry exists; this feature appends `json.not_int` only.
- The Python `repr` spellings in SC-004 are those of CPython 3 (`repr(1e16) == '1e+16'`, `repr(1e-05) == '1e-05'`).
- The MG-1006 caller map lists the readers that later adopt strict mode; this feature only provides it.
