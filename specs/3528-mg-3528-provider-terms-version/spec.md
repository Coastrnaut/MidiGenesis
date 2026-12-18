# Feature Specification: Paid-run records name the version of the provider's terms

**Feature Branch**: `feat/mg-3526-3528`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3528. Paid-run records name the version of the provider's terms (source RP-738). AC-1: the record
of each paid key has the version or date of the terms that applied, and where they were read; no part of the key is stored.
AC-2: a paid run refuses to start without that field."

**Note for the owner**: once this lands, a paid API run on the key ring will not start until each key it may use has its
provider terms recorded (`studio keys terms <key-label> --version ... --source ...`). Decision 198's 5 USD calls and the
Jan 1 API experiments need terms recorded first. The CLI subscription route (factory runs, X1-X4, the industrial pilot
option A) is not affected.

## Clarifications

### Session 2026-12-18

- Q: Where is the terms check made: at each entry point that starts a paid run, or once in the key ring's preflight that every paid API request passes through? → A: Once, in the key ring preflight (the CLI, the studio and the GUI all reach paid keys only through it), so no entry point can skip it. Reversible lead decision (autonomous run).
- Q: Does the GUI keys panel get a terms editor in this feature? → A: No; terms are recorded with `studio keys terms`, and the panel shows the refusal message like any other key ring refusal. A panel editor can be a later id. Reversible lead decision (autonomous run).
- Q: Is a key's terms reading required for keys that a request cannot reach (removed, exhausted, or after the key actually chosen)? → A: No; only the key the preflight would reserve on is checked (the active key, or the key it would roll over to). Reversible lead decision (autonomous run).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Record which provider terms apply to a paid key (Priority: P1)

The person who runs paid experiments reads the provider's terms (commercial terms, usage policy) before using a paid key.
They record, for that key, the version or date of the terms and where they read them (a URL or a document name). Later
readers of the key ring see which terms applied, so ownership of the MIDI made with that key can be stated per run.

**Why this priority**: Without it, no paid run can say under which terms its output was made (RP-738 finding i11701).

**Independent Test**: Add a key label to a fresh key ring ledger, record its terms, list the ring: the key shows the terms
version and source; the ledger file holds them and no key text.

**Acceptance Scenarios**:

1. **Given** a key ring with key `k1` and no terms, **When** the person runs `studio keys terms k1 --version 2026-11-01
   --source https://example.invalid/terms`, **Then** the ledger is saved with terms {version 2026-11-01, source that URL,
   recorded_at the UTC time} on `k1`, and `studio keys list` shows them.
2. **Given** the same command with a value that starts with `sk-` or otherwise looks like an API key, **When** it runs,
   **Then** it is refused with `keyring.terms_invalid`, nothing is saved, and the message does not repeat the value.
3. **Given** a label that is not in the ring, **When** terms are recorded for it, **Then** it is refused with
   `keyring.unknown_label` and nothing is saved.
4. **Given** a key with terms, **When** terms are recorded again, **Then** the new terms replace the old ones (the most
   recent reading applies) and the ledger is saved atomically.

---

### User Story 2 - A paid run refuses to start on a key without terms (Priority: P1)

A paid API run on the key ring checks, before anything is sent, that the key it is about to use has terms recorded. If
not, the run does not start and the person is told exactly how to fix it.

**Why this priority**: AC-2; a record that may be skipped is not a record.

**Independent Test**: A key ring session whose active key has no terms refuses its first preflight with
`keyring.terms_missing`; after recording terms, the same preflight succeeds.

**Acceptance Scenarios**:

1. **Given** an active key `k1` with no terms, **When** a paid request asks the key ring for a key (preflight), **Then**
   it is refused with `keyring.terms_missing`, nothing is reserved or sent, and the message names the fix
   `studio keys terms k1 --version ... --source ...`.
2. **Given** `k1` has terms and `k2` does not, **When** a preflight would roll over from `k1` to `k2`, **Then** it is
   refused with `keyring.terms_missing` naming `k2`, and no rollover is applied.
3. **Given** every key the request could use has terms, **When** preflight runs, **Then** it behaves exactly as before
   this feature (same choice of key, same reservation, same records).

---

### User Story 3 - Old ledgers keep working unchanged (Priority: P2)

A ledger written before this feature (no terms anywhere) loads, lists and saves with the same bytes.

**Why this priority**: existing records must not change unless versioned (lead guard rail).

**Independent Test**: Load a pre-feature ledger fixture and save it: the bytes are identical.

**Acceptance Scenarios**:

1. **Given** a pre-feature ledger file, **When** it is loaded and saved with no change, **Then** the saved bytes equal the
   original bytes.
2. **Given** a ledger with terms on one key, **When** it is loaded and saved, **Then** only that key carries a `terms`
   object.

### Edge Cases

- A removed key keeps its terms (history); it is never used, so it is never checked.
- A ledger whose `terms` object is malformed (missing version or source, extra fields, wrong types) is refused as
  `keyring.ledger_corrupt`, like any other malformed ledger field.
- Values with control characters, leading or trailing spaces only, empty, or over 200 characters are refused with
  `keyring.terms_invalid`.
- A value that is 40 or more characters drawn only from letters, digits, `-` and `_` (the shape of a key) is
  refused, so a pasted key is never stored as terms text. URLs (they contain `:` and `/`) and dates are accepted.
- The check runs before the existing combined-cap and hard-stop logic changes anything: a refused preflight leaves the
  ledger unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each key in the key ring ledger MAY carry `terms` = {`version`, `source`, `recorded_at`}: the version or date
  of the provider terms that applied, where they were read, and the UTC time they were recorded.
- **FR-002**: `terms` is written only when set. A ledger without terms loads and saves byte-identically to before
  (same format name `mg.keyring_ledger/1`; the field is additive and optional).
- **FR-003**: A new person action `studio keys terms <key-label> --version TEXT --source TEXT [--ledger PATH] [--json]`
  records the terms on one key and saves the ledger atomically. Errors: `keyring.unknown_label`, `keyring.terms_invalid`,
  `keyring.ledger_write`; usage errors when `--version` or `--source` is missing.
- **FR-004**: `version` and `source` are 1..200 printable characters, not blank, and are refused (`keyring.terms_invalid`)
  when they look like a key: starting with `sk-`, or 40 or more characters drawn only from letters, digits, `-` and `_`.
  The refusal message never repeats the value.
- **FR-005**: `studio keys list` (and the key ring view) shows each key's terms (version, source, recorded_at) when recorded; the field is absent when none.
- **FR-006**: Every key ring preflight (the start of a paid API request on the key ring) refuses with
  `keyring.terms_missing` when the key it would use has no terms. The message is: "key <label> has no provider terms
  recorded; run `studio keys terms <label> --version ... --source ...` first; nothing was sent". Nothing is reserved,
  rolled over, recorded or sent.
- **FR-007**: When every key a preflight could use has terms, the preflight's behaviour and records are unchanged.
- **FR-008**: No part of any key is read, stored, logged or shown by this feature; tests use labels only and never key
  text.
- **FR-009**: The CLI subscription route and the factory runner are not changed (they do not use the key ring).
- **FR-010**: The GUI keys panel is not changed in this feature; its refusals show the FR-006 message.

### Key Entities

- **Key terms**: version (or date) of the provider terms, source (where they were read), recorded_at (UTC). Belongs to one
  key label in the key ring ledger.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In tests, 100% of paid preflights on a key without terms are refused before anything is reserved or sent,
  and the refusal names the fix command with the key's label.
- **SC-002**: A pre-feature ledger fixture round-trips byte-identically (0 bytes differ).
- **SC-003**: Recording terms for a key and listing the ring shows the same version and source; a key-shaped value is
  refused in 100% of planted cases and never appears in output.
- **SC-004**: With terms on every key, the existing key ring tests pass unchanged apart from recording terms in their setup.

## Assumptions

- "Paid key" means a Claude API key in the key ring (MG-871); "paid run" means any request dispatched through the key ring.
  The CLI subscription route bills no key and is out of scope.
- The person reads the terms; the product does not fetch them (offline default, no outbound connection).
- One terms reading per key; a later reading replaces the earlier one. The rollover journal already records which key
  served each request, so the terms that applied are found through the key.
- `recorded_at` uses the key ring session clock (UTC text, same format as rollover records).
