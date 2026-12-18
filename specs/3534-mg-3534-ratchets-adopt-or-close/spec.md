# Feature Specification: Two proposed limits (P3 and P7) are adopted or closed

**Feature Branch**: `feat/mg-3532-3535` (folder `specs/3534-mg-3534-ratchets-adopt-or-close`)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3534 (source RP-773). Research's gate-time profile (docs/lab/eng-support/gate-time-profile.md on
research/paper, section 7) proposed P3, "run the negative checker self-tests only when checker files change" with a
`checker-selftest` label, and P7, "add a CI-parity smoke to the lead gate for CI-only failure classes". Neither was
adopted or closed on record, and the process asks that came with them (RP-773's rows) have no home.

## Clarifications

### Session 2026-12-18

- Q: What are the look-again conditions for P3 and P7? → A: P3: when phase 2 stops CI from running the self-tests on
  every main push, or when the gate's test-product step takes more than 30 minutes on three gates in a row. P7: when a
  failure passes the lead gate and fails CI on the same revision twice within 7 days, or CI on main stays red for more
  than 6 hours (P7's own acceptance 2).
- Q: What does "record only" mean for a row? → A: The row is a record (a waiver, a data table, a list) with no open
  ask; its home is the file named, and nothing is to be built.
- Q: Does "fuzz recheck" have enough source text to place? → A: No; codex-wave-018:26 names it only. It is open and
  goes to "Unallocated and held items" with that gap stated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader learns the state of P3 and P7 in one place (Priority: P1)

A lead, PM or researcher asks whether P3 and P7 were adopted. They open the engineering backlog and find one row per
proposal: done (with the test name), not adopted (with the reason and when to look again) or open (with an id).

**Why this priority**: AC-1; without the record the proposals stay half-open and come back at every steering round.

**Independent Test**: read the new backlog section; each of P3 and P7 has exactly one state, and every fact behind
the state (label absent, test names, CI commands) can be checked in the repository.

**Acceptance Scenarios**:

1. **Given** the backlog, **When** a reader looks up P3, **Then** it is marked not adopted, with the reason (the fast
   gate of owner decision 96 already limits the gate to product guards, and CI runs every self-test on every main
   push, which meets P3's own acceptance 2 and 3) and the condition to look again.
2. **Given** the backlog, **When** a reader looks up P7, **Then** it is marked not adopted, with the reason (every Qt
   test is registered headless, the PowerShell owner-script check is now C++ and in the gate, and the remaining
   CI-only causes, runner disk limits and the Qt install action, cannot run in a local step) and the condition to
   look again.
3. **Given** either row, **When** a reader looks for who decided, **Then** it names the reversible lead decision of
   2026-12-18 under MG-3534 and research's owner-packet card 29 ("no owner words").

---

### User Story 2 - Each process ask that came with them has a home or a reason (Priority: P1)

**Why this priority**: AC-2; RP-773 found asks that no item carries.

**Independent Test**: every RP-773 row other than P3 and P7 appears once in the new section with a state and either a
named home (a registered test, a file, a gate step or an id) or a reason why none.

**Acceptance Scenarios**:

1. **Given** RP-773's rows (anchor fix, coverage-index count check, python-check-profile, MG-1185 ratchet data,
   ebr-007 waiver, engineering allow-list, core-step dropped tests) and codex-wave-018:26's uncarried asks (PAUSE
   marker in every driver, anchor wording, fuzz recheck, inventory evidence), **When** a reader reads the section,
   **Then** each has one row with a state and a home or reason.
2. **Given** an ask whose meaning cannot be recovered from the sources open on main, **When** it is recorded, **Then**
   it is marked open and gets a row in "Unallocated and held items" stating what is unknown.
3. **Given** a row that names a check retired by phase 2 D3 (cf1b87619), **When** a reader reads it, **Then** it says
   the check was retired and where the data or behaviour now lives.

### Edge Cases

- A row whose check was delivered and later retired is recorded as such, not as "done".
- Steer rows research cannot open are stated from what engineering can see on main and steer/codex.
- Nothing in the gate, CI or tests changes; the record is the whole change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: docs/lab/engineering/backlog.md MUST gain one section listing P3, P7 and every RP-773 process ask, one
  row each, with the state (done, not adopted, record only, not carried, open), the evidence and the home or reason;
  "not carried" means an ask with no current owner and a stated reason.
- **FR-002**: The P3 and P7 rows MUST each give the reason and a concrete condition to look again.
- **FR-003**: A "done" row MUST name a registered test (present in `ctest -N` of the current Release tree) or a gate
  step; a test that is no longer registered MUST NOT be named as the current holder.
- **FR-004**: Each open ask MUST also get a row in "Unallocated and held items", with what is unknown.
- **FR-005**: The section MUST name the reversible lead decision (2026-12-18, MG-3534) and research's owner-packet
  card 29 as the basis for "not adopted".
- **FR-006**: No gate step, CI job, test registration or label MUST change.
- **FR-007**: The tracked docs count MUST not grow (the section goes into an existing file).

### Key Entities

- **Disposition row**: item, source row id, state, evidence, home or reason, look-again condition (P3 and P7 only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 proposals have one state with a reason and look-again condition.
- **SC-002**: 11 of 11 process asks and records (7 RP-773 rows plus 4 uncarried asks) have one state and a home or
  reason.
- **SC-003**: Every test name in the section is registered in the current Release tree.
- **SC-004**: The jargon checks pass, and no new tracked docs file is added outside the spec folder.

## Assumptions

- No owner words are needed (owner packet card 29, "Owner ruled? Not shown"; "No owner words"); the lead takes the
  conservative option, keeping the gate as it is, and records it as reversible.
- research/paper's gate-time-profile.md section 7 is the authoritative text of P3 and P7.
- Documentation only.
