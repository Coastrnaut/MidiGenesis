# Feature Specification: The Claude keys window says what governs the studio's sends, and keys import prints no part of a key

**Feature Branch**: `spec/t1-parts` (part M, MG-4535)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4535 (MONEY, SECRETS). Ledger AC-1: the window states what governs sends. AC-2: keys import prints no part of a key.

## Words

- **Key ring**: the ledger of up to five Claude keys with caps, spend, the active key and the rollover log (MG-872), and their stored credentials.
- **Studio's own sends**: Claude API requests the studio makes for its roles, Compose and the factory's API arm.

**The gap in this version** (read in the code at e38055a034, not reproduced):

- The Claude keys window (`src/gui/keys_panel.cpp:106-136`, opened from Provider studio, `src/gui/provider_studio.cpp:208-221`) says "Combined cap ...
  Active key ... Paid dispatch stops at 2026-12-12 23:59 EST" (`kKeyRingHardStopText`, `include/midigenesis/ai/key_ring.h:40`). A reader takes this to
  govern the studio's sends.
- The ring's credential source (`makeKeyRingCredentialSource`, `src/qt/key_ring_vault.cpp:54`) is called only by tests and `real_validation`
  (`real_validation.cpp:3271`, `:6980`). `connectCredentialSource` (:63) has no caller. The studio's own sends use the Claude account key of Provider studio,
  so neither the ring's caps nor its hard stop apply to them. The hard-stop date is also past.
- `studio keys import --file PATH` prints `"masked": "...abcd"` per key (`src/cli/studio/studio_keys.cpp:308`, `:390`): the last four characters of each
  secret, in output that is logged and pasted.

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: How can a person tell their imported keys apart without any key characters? → A: By line number and label only (k1..k5, given at import); no fingerprint or hash prefix, because a short hash of a key can still help an attacker match it.
- Q: Is the old `masked` field kept empty or removed from the import JSON? → A: Removed; the JSON schema of `studio keys import` drops it and its schema test changes with it (a changed public contract under this id).
- Q: Where does the window name the studio's budget? → A: "Provider studio > Cost and budget", the box title as shown on that page; one sentence, no link.
- Q: Is the window's "Combined cap" line kept? → A: Yes, labelled "for the lanes that use the key ring"; the numbers stay, only what they govern is said.
- Q: Does the date check use the computer's clock? → A: Yes, the local clock at the moment the window is shown; a test sets the date through the panel's existing time seam or by a fixture ledger with a past stop.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The window tells the truth about what stops a send (Priority: P1)

**Why this priority**: a person who trusts a cap that is not applied may spend without a limit.

**Independent Test**: offscreen, open Provider studio > Claude keys with a ring ledger: the summary line names what the ring governs (the `real_validation`
lanes) and what governs the studio's own sends (the budget on Provider studio's Cost and budget box); no past date is named as a coming stop.

**Acceptance Scenarios**:

1. **Given** a ring ledger, **When** the window opens, **Then** it says that the ring's caps and stop apply to the experiment lanes that use the ring, and
   that the studio's own sends use the Claude account key and the studio's budget, naming that box.
2. **Given** the hard-stop date is past, **Then** the window says that paid dispatch through the ring is stopped since that date, not "stops at".
3. **Given** no ledger, **Then** the window says the ring is empty and governs nothing.

### User Story 2 - keys import prints no part of a key (Priority: P1)

**Independent Test**: `midigenesis_ws studio keys import --file K` with two fixture keys: no 4-character window of either key appears in stdout, stderr,
the ledger or the log; each line is reported by its line number and label.

**Acceptance Scenarios**:

1. **Given** a key file, **When** it is imported (or `--dry-run`), **Then** each imported line is reported by line number, label and cap, with no key
   characters; a fingerprint is not printed either.
2. **Given** a duplicate, **Then** it is reported by line number and the label it duplicates (as today).

### User paths (B13.6)

```
PATH      window: studio (offscreen) > Provider studio > Claude keys...
INPUT     a ring ledger with two keys and the hard-stop date in the past
SEES      the summary says which sends the ring governs and that the studio's own sends use the account key and the Cost and budget box; "stopped since"
STORED    nothing changed in the ledger or the credential store
KILL      close and reopen: the same text
NOT       an empty ledger: "the ring is empty and governs nothing"
TEST      backlog.mg_4535.ac01 (claude_key_routes_check keysPanelSaysWhatGoverns, new), gate tier, offscreen
```
```
PATH      command: midigenesis_ws studio keys import --file KEYS.txt (and --dry-run)
INPUT     two fixture keys in a temporary file, an isolated credential prefix
SEES      JSON: per line, line, label and cap; counts
STORED    ledger and isolated credential store hold the keys; no output, ledger or log holds any 4-character window of a key
KILL      kill after the vault write: the rollback leaves no half import (as today)
NOT       a refused line: line number and code only
TEST      backlog.mg_4535.ac02 (keys_cli_check, its masked assertion inverted), gate tier, runs the binary
```

### Edge Cases

- Keys shorter than four characters: nothing printed (as now for the masked field, which goes away).
- `studio keys list` (or any other keys command) printing key characters: the same rule; the test scans every keys command's output.
- A future feature wires the ring into the studio's sends: the window text then changes with it (its promise text, A8).
- Translations: the summary is one translatable string with the box name as an argument.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Claude keys window MUST state which sends the ring governs (the lanes that use it) and that the studio's own sends use the Claude account
  key and the studio's budget, naming where that budget is set.
- **FR-002**: A ring stop date in the past MUST be shown as "stopped since <date>"; a future one as "stops at <date>".
- **FR-003**: The window MUST NOT claim a cap or stop for sends it does not govern.
- **FR-004**: `studio keys import` and every other `studio keys` command MUST print no characters of any key, in any output, the ledger or a log.
- **FR-005**: Import results MUST identify lines by line number, label and cap only.
- **FR-007**: The import JSON MUST drop the `masked` field (schema changed with it); no fingerprint or hash prefix replaces it.
- **FR-006**: Nothing about the keys, caps or sends changes; the change is in words and output only.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-003 | `backlog.mg_4535.ac01` keysPanelSaysWhatGoverns (new, tests/gui/claude_key_routes_check.cpp), gate, offscreen | today's "Paid dispatch stops at" |
| FR-002 | same test with a past and a future date | the date shown as coming |
| FR-004, FR-005 | `backlog.mg_4535.ac02` (tests/cli/studio/keys/keys_cli_check.cpp, the masked check :559 inverted, 4-character window scan of every output :619) | last 4 printed (today) |
| FR-006 | `backlog.mg_4060.us1_keys_panel` and the keys CLI checks unchanged otherwise | |

### Key Entities

- **Governance line**: the window's summary sentence: what the ring governs, what governs the studio's own sends, the stop date's state.

## Success Criteria *(mandatory)*

- **SC-001**: 0 four-character windows of any fixture key in all keys command outputs, the ledger and the log.
- **SC-002**: The window's summary names the studio budget box in 3 of 3 ledger states (empty, past stop, future stop).

## Assumptions

- Wiring the ring into the studio's sends is not part of this feature (a capability change would need its own id).
- Same place, other ids: MG-872, MG-4060 (key routes), C32, C34 (keys import), MG-4554, MG-4558 (part M).
- Promise texts for converge (A8): the user guide's Claude keys paragraph says what the ring governs; test backlog.mg_4535.ac01.
