# Feature Specification: The Claude keys window says what governs the studio's sends, and keys import prints no part of a key

**Feature Branch**: `spec/t1-parts` (part M, MG-4535)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4535 (MONEY, SECRETS). Ledger AC-1: the window states what governs sends. AC-2: keys import prints no part of a key.

## Words

- **Key ring**: the ledger of up to five Claude keys with caps, spend, the active key and the rollover log (MG-872), and their stored credentials.
- **Studio's own sends**: Claude API requests the studio makes for its roles, Compose and the factory's API arm.

**The gap in this version** (read in the code at e38055a034, not reproduced; code places in plan.md, "Code places"):

- The Claude keys window, opened from Provider studio, says "Combined cap ... Active key ... Paid dispatch stops at 2026-12-12 23:59 EST" (a date built into
  the program). A reader takes this to govern the studio's sends.
- Only tests and the `real_validation` experiment lanes take their keys from the ring. The studio's own sends use the Claude account key of Provider studio,
  so neither the ring's caps nor its stop date apply to them. The stop date is also past. (This rests on finding no other user of the ring's keys in the code.)
- `studio keys import --file PATH` prints `"masked": "...abcd"` per key: the last four characters of each secret, in output that is logged and pasted. The
  public command page says the same (docs/cli/README.md:3889: "no key text is ever shown (masked last 4 at most)").

## Clarifications

### Session 2026-12-24

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: How can a person tell their imported keys apart without any key characters? → A: By line number and label only (k1..k5, given at import); no fingerprint or hash prefix, because a short hash of a key can still help an attacker match it.
- Q: Is the old `masked` field kept empty or removed from the import JSON? → A: Removed; the JSON schema of `studio keys import` drops it and its schema test changes with it (a changed public contract under this id).
- Q: Where does the window name the studio's budget? → A: "Provider studio > Cost and budget", the box title as shown on that page; one sentence, no link.
- Q: Is the window's "Combined cap" line kept? → A: Yes, labelled "for the lanes that use the key ring"; the numbers stay, only what they govern is said.
- Q: Does the date check use the computer's clock? → A: Yes, the local clock at the moment the window is shown. The window has no clock a test can set today, and the
  stop date is built into the program, so the plan adds one: the window takes an optional clock (default: the computer's clock); a test passes a time before the
  built-in stop date ("stops at") and one after it ("stopped since").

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
- **FR-008**: The public command page docs/cli/README.md:3889 (the `studio keys import` row) and the generated command catalog it links
  (tests/resources/generated/reference/cli/command-catalog.md, `studio-keys-import`) MUST say that no key text is ever shown, not even a part of it; the words
  "masked last 4 at most" go.

### Tests and planted faults

| Req | Test (where it runs) | Planted fault |
|-----|------|------|
| FR-001, FR-003 | `backlog.mg_4535.ac01` keysPanelSaysWhatGoverns (new, tests/gui/claude_key_routes_check.cpp), gate, offscreen | today's "Paid dispatch stops at" |
| FR-002 | same test with a past and a future date | the date shown as coming |
| FR-004, FR-005 | `backlog.mg_4535.ac02` (keys CLI check: today's masked assertion inverted; a 4-character window scan of every keys command's output, the ledger and the log) | last 4 printed (today) |
| FR-006 | `backlog.mg_4060.us1_keys_panel` and the keys CLI checks unchanged otherwise; `backlog.mg_4535.ac02`: ledger caps, spend and active key byte for byte as before an import with the old build | a cap or the active key changed by the import |
| FR-007 | `backlog.mg_4535.ac02`: the import JSON has no `masked` field and no fingerprint; the JSON schema test of `studio keys import` with the field gone | the field kept empty, or a hash prefix in its place |
| FR-008 | `docs.mg_4535_keys_text` (new, CI docs): README.md:3889 and the catalog entry have no "masked" and say no key text is shown | page unchanged |
| SC-001 | `backlog.mg_4535.ac02` | as FR-004 |
| SC-002 | `backlog.mg_4535.ac01` (empty, past stop, future stop through the window's clock) | as FR-001 |

### Key Entities

- **Governance line**: the window's summary sentence: what the ring governs, what governs the studio's own sends, the stop date's state.

## Success Criteria *(mandatory)*

- **SC-001**: 0 four-character windows of any fixture key in all keys command outputs, the ledger and the log (test `backlog.mg_4535.ac02`).
- **SC-002**: The window's summary names the studio budget box in 3 of 3 ledger states (empty, past stop, future stop) (test `backlog.mg_4535.ac01`).

## Assumptions

- Wiring the ring into the studio's sends is not part of this feature (a capability change would need its own id).
- Same place, other ids: MG-872, MG-4060 (key routes), C32, C34 (keys import), MG-4554, MG-4558 (part M).
- Promise texts for converge (A8): the window's own summary (test `backlog.mg_4535.ac01`) and the README row of FR-008 (test `docs.mg_4535_keys_text`). The user
  guides have no Claude keys paragraph; none is added.
