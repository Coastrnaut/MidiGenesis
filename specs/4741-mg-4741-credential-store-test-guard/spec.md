# Feature Specification: A test run can never read, overwrite or delete the person's stored keys

**Feature Branch**: `feat/mg-4741-4742-test-guards`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4741: "With MG_NO_LIVE_CALLS=1 the platform credential store (Windows Credential Manager, macOS Keychain, Linux
Secret Service) and the command-line key ring refuse read, write and delete of every target that is not a test target,
before any call to the operating system. A refused read behaves like no key stored; write and delete fail with a clear
code. Without the variable, behaviour is unchanged."

## Background

`MG_NO_LIVE_CALLS=1` marks a run that must not reach anything real (MG-3774). Every CTest test runs with it. Until now it
stops model calls only. A window that a test opens without naming a credential store uses the platform's own store, so on
a developer's computer it reads the person's real Claude key; a test that saves or removes a key in such a window would
overwrite or delete it. The command-line key ring (`studio keys`) keeps a second set of stored keys with the same gap.

Stored keys are found by a name, here called the target. The real targets are `MidiGenesis/claude-api-key` (the Claude
key), `MidiGenesis/claude-api-key/ring/<label>` (key ring) and `MidiGenesis/compatible-token/<host>:<port>` (the token of
a local or compatible server). Tests that use the platform's store on purpose name targets below `MidiGenesis/test/`.

## Clarifications

### Session 2026-12-25

No one was asked; each answer is a documented default that can be changed later.

- Q: Some tests use names such as `MidiGenesis/test-mg172-<random>` with the real store. Do they count as test targets? → A: No.
  One narrow rule is easier to check: only names below `MidiGenesis/test/`. The one test that used the other form with the real
  store is renamed. Names of that form in stores that live only in a test's memory are not affected (FR-002, FR-010).
- Q: Does a refused read write a log line? → A: No. Many windows look for a key when they open, and FR-003 asks for the same
  behaviour as an empty store. A refused write or delete returns its code to the caller, which shows or reports it (FR-003, FR-004).
- Q: Which answer comes first when the key is malformed and the target is real? → A: The answer about the key's shape, as before.
  Neither answer reaches the operating system (Edge Cases).
- Q: Does the rule also apply when a test puts an in-memory stand-in behind one of the three platform stores? → A: Yes; the rule
  belongs to the store, not to what is behind it. That is what lets a stand-in prove it. Tests with such a stand-in use a test
  target (FR-009, FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The person's keys are safe while tests run (Priority: P1)

A developer whose own Claude key is stored on the computer runs the tests. Whatever window or command a test opens, the
stored keys and server tokens are not read, changed or deleted.

**Why this priority**: a lost or leaked key costs the person money and access, and nothing would report it.

**Independent Test**: with the variable set and a recording stand-in in place of the operating system's store, ask each
platform's store and the key ring to read, write and delete each kind of real target; the stand-in records no call.

**Acceptance Scenarios**:

1. **Given** `MG_NO_LIVE_CALLS=1` and a window opened with no credential store named, **When** it looks for the Claude key,
   **Then** it opens and shows that no key is stored, and the operating system's store is not called.
2. **Given** the same window, **When** a key is saved or removed, **Then** the action fails with `cred.live_refused`, the
   stand-in records no call, and what it holds is unchanged.
3. **Given** `MG_NO_LIVE_CALLS=1`, **When** the token of a local or compatible server is looked for, **Then** the answer is
   "no token stored" with no call to the operating system's store.
4. **Given** `MG_NO_LIVE_CALLS=1` and no test key-ring prefix, **When** the command-line key ring checks, adds or removes a
   key, **Then** the check says no key is stored, and add and remove fail with `cred.live_refused`, with no call to the
   operating system's store.

---

### User Story 2 - Tests of the store itself keep working (Priority: P1)

A test that checks the platform's store with a made-up key under a test target still writes, reads and deletes it.

**Why this priority**: without it the store's own tests would have to be switched off.

**Independent Test**: with the variable set, write, read and delete a made-up key under `MidiGenesis/test/<random>`.

**Acceptance Scenarios**:

1. **Given** `MG_NO_LIVE_CALLS=1` and a target below `MidiGenesis/test/`, **When** a key is written, read and deleted,
   **Then** each step works as it does without the variable.

---

### User Story 3 - A person using the program sees no change (Priority: P1)

Without the variable, saving, reading and removing keys works exactly as before.

**Why this priority**: the guard must not cost anyone their connection.

**Independent Test**: with the variable absent and a recording stand-in, the same calls reach the stand-in, with the same
answers, codes and messages as before.

**Acceptance Scenarios**:

1. **Given** the variable is absent, **When** any target is read, written or deleted, **Then** the call reaches the
   operating system's store and the answer, code and message are the ones used before this feature.

### Edge Cases

- The variable has a value other than exactly `1`: the guard is off, as for model calls (MG-3774).
- The variable changes while the program runs: each read, write or delete looks at its value at that moment.
- A target that only resembles a test target (`MidiGenesis/test-x`, `MidiGenesis/test`, `MidiGenesis/test/` with nothing
  after it, `midigenesis/test/x`, ` MidiGenesis/test/x`, `Other/MidiGenesis/test/x`, or an empty target): refused.
- A malformed key: it is refused with the code it had before (for example `cred.too_short`), also with the guard on; no
  call is made in either case.
- "Remove key" on the account page while the guard is on: it reports `cred.live_refused`, not "no key was stored".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `MG_NO_LIVE_CALLS` exactly `1`, the Windows, macOS and Linux credential stores MUST refuse to read, write
  or delete any target that is not a test target, before any call to the operating system. The rule holds whatever is behind
  the store.
- **FR-002**: A test target MUST be exactly: a name that starts with `MidiGenesis/test/` (this spelling and case) and has at
  least one more character. No real target name (Claude key, key ring, server token) may match.
- **FR-003**: A refused read MUST give the same answer as "nothing is stored", so a window opens as it does for a new person.
  No log line is written for it.
- **FR-004**: A refused write or delete MUST fail with the code `cred.live_refused` and a message that names the variable and
  says that nothing was changed. The message MUST NOT contain the key.
- **FR-005**: The command-line key ring MUST follow FR-001 to FR-004 for every label of its real ring. With the guard on and no
  test prefix, neither the key commands nor the studio's key window may use the person's key-ring record (labels, caps, spend,
  terms) as their default: a command then asks for `--ledger` with `studio.host.no_key_store`, and the window shows an empty ring.
  Without a record, the window's add, remove and set-cap actions MUST each say that there is no record and that nothing was
  changed, before the clipboard is read, a key is stored or a file is written.
- **FR-006**: Server tokens and the studio's key ring MUST be covered by the same rule, because they are kept in the same store.
- **FR-007**: Without the variable (or with another value), every answer, code, message and call to the operating system MUST be
  the same as before this feature.
- **FR-008**: A refused "remove key" on the account page MUST be reported as refused with `cred.live_refused`.
- **FR-009**: The tests MUST prove the refusals through a recording stand-in. No test may name a real target while the real
  store is behind it, also not when the guard is broken on purpose.
- **FR-010**: Existing tests that use the platform's store MUST use test targets as FR-002 defines them.

### Key Entities

- **Target**: the name under which a key or token is stored.
- **Test target**: a target that FR-002 accepts; only made-up keys are kept under it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With the guard on, 0 calls reach the stand-in for read, write and delete over all three kinds of real target, on
  the three platform stores and the command-line key ring.
- **SC-002**: With the guard on, a write, read and delete under a test target all succeed.
- **SC-003**: With the guard off, each read, write and delete reaches the stand-in once, for the real target names too.
- **SC-004**: Each refusal has a planted fault (the check taken out) that turns its test red without reaching a real store.
- **SC-005**: Every existing test whose result changes because it had seen the real key is named in the delivery report.
- **SC-006**: With the guard on, `keys caps` and `keys terms` without `--ledger` are refused, and a planted record in
  the studio's place keeps every byte.

## Assumptions

- The existing switch is reused; there is no new variable.
- Encrypted transcripts and session audits use the operating system's file encryption, not a stored key with a name; they
  read and change no stored secret, so they are outside this feature.
- The key file a person chooses is an ordinary file, not a stored credential; it is outside this feature.
- **Known limit**: ten existing tests write made-up keys under `MidiGenesis/test/` to the computer's real credential store. The
  guard lets them, because these are test targets, and a run that is killed can leave such an entry behind. Three of their
  source files (`keys_cli_check.cpp`, `test_credentials.cpp`, `test_credentials_multikey.cpp`) also call Windows directly, past
  every store, so the guard cannot see those calls; today they use test names only. Both are left to MG-4831 (an in-memory
  store for these tests). Until then the ten run only in the gate.
- Programs started without the variable are covered by MG-4742 for test programs, and by design not for the product.
