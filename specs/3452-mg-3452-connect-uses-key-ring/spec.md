# Feature Specification: real_validation connect uses the key ring like bench and aisong (MG-3452)

**Feature Branch**: `feat/mg-3437-3462-cli-messages`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3452 (owner decision 2026-12-12, RP-758): AC-1: `real_validation connect` without `--preflight`
resolves the key through the key ring as bench and aisong do, instead of failing with `keyfile.path_empty`. AC-2: a test
with a mock key ring and no key file shows connect resolves the ring key; no key value is printed or logged; no network
in the test. Brief: never read or log key text.

## Clarifications

### Session 2026-12-18

- Q: Should a key-ring connect book anything to the ring or its share? → A: No; connect only lists models (no paid request), so nothing is reserved or charged and the ledger's amounts are unchanged (conservative default).
- Q: Should `--key-file` beside `--share` be ignored (as bench does) or refused? → A: Refused with exit 2, so an operator never believes a key file was used (conservative security default).
- Q: Does the connect check still store the key under its test-scoped credential target and delete it after? → A: Yes, unchanged from the key-file route; the target is removed and verified absent (autonomous default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Connect check on the key ring (Priority: P1)

An operator checks that the studio can connect to Claude with the paid-run client: `mg_real_run connect --share
research --out DIR`. Today the command only knows `--key-file` and fails with `keyfile.path_empty`, while bench and
aisong already take their key from the key ring (the key-ring ledger's active key, kept in secure storage). With this
change connect takes the same key the same way and records only the key's label, length and last four characters.

**Why this priority**: the whole ledger row.

**Independent Test**: run connect in mock mode with a mock key-ring ledger, `--share research` and no key file; it
connects to the mock model list and records the ring key's label.

**Acceptance Scenarios**:

1. **Given** a mock key-ring ledger whose active key is `k1` and no key file, **When** `connect --share research
   --key-ring-ledger L --mock yes --local no` runs, **Then** it exits 0, the result's Claude block is connected, and the
   key record names the source "key ring" and the label `k1`.
2. **Given** the same run, **When** every file in the output folder and the key-ring folder is searched,
   **Then** the full key text appears nowhere.
3. **Given** `--share` and `--key-file` together, **When** connect runs, **Then** it refuses with a usage message
   (the key ring never reads a key file) and sends nothing.

---

### User Story 2 - The key-file route is unchanged (Priority: P2)

**Acceptance Scenarios**:

1. **Given** no `--share`, **When** connect runs with `--key-file`, **Then** it behaves exactly as before; without a key
   file it still reports `keyfile.path_empty`.

### Edge Cases

- No usable key in the ring (all used up or missing from secure storage): the Claude block records the ring's reason
  code and connect fails without sending.
- The key-ring ledger cannot be opened: the error code is recorded and nothing is sent.
- `--preflight yes` still runs the no-send probe and stops before connect (unchanged).
- The test never opens the network; the mock model listing is used and the test credential target is removed after use
  (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--share`, connect MUST take its Claude key from the key ring exactly as bench and aisong do (the
  ring's active key; in mock mode the mock ring key).
- **FR-002**: The key record MUST hold only the source ("key ring"), the label, the length and a masked last four
  characters; the key text MUST NOT be printed, logged or written.
- **FR-003**: With `--share`, `--key-file` MUST be refused (exit 2) before anything is read or sent.
- **FR-004**: Without `--share`, connect is unchanged.
- **FR-006**: A key-ring connect MUST NOT reserve or charge any amount in the key-ring ledger or the share's spend file.
- **FR-005**: When the ring has no usable key or cannot be opened, connect MUST record the reason code, send nothing and
  exit non-zero.

### Key Entities

- **Key ring**: the ledger of key labels, caps and the active label; keys themselves live in secure storage.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The mock key-ring connect run exits 0 and records label `k1` (1 of 1).
- **SC-002**: 0 occurrences of the key text in the output folder and the key-ring folder; the command prints only the label (key-ring notices) and the masked form.
- **SC-003**: The existing key-file connect tests still pass unchanged.

## Assumptions

- `--share` (the Round 6 key-ring route) is what selects the ring, as for bench and aisong.
- No score, metric or chart number changes; no paid request is made by any test.
