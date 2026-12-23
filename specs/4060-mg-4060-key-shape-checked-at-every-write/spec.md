# Feature Specification: The key shape is checked at every write of a Claude key

**Feature Branch**: `fix/mg-4060-key-shape`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4060, from the re-check of MG-1300 (gaps G1 and G4): "a key of another provider then overwrites a working
Claude key and is sent to Anthropic with the next request"; the full shape check belongs in one place that every write of
a Claude key passes through, and again where a stored key is read for a request.

## Clarifications

### Session 2026-12-22

Every answer is the recommended option, taken by the builder as a reversible decision.

- Q: Does the stricter check also hold when the person has set another Claude endpoint address, whose operator may issue
  keys of another shape? → A: Yes. The connect dialog refuses such keys already, and one rule is safer than two. A person
  who used such a key until now is told that the stored key is not usable; the key itself is left in place.
- Q: May the credential store itself refuse a foreign key? → A: No. The same store also holds the tokens of compatible
  servers, so it keeps the length and character rule. The check is in the common write step, and a source check fails when
  a new route writes to the store around that step.
- Q: What happens to a wrong value that is already stored? → A: It is left in place, never handed to a request, and named as
  not usable. The person replaces or removes it.
- Q: Is a wrong value kept in memory as a known secret after a refusal? → A: No. The input field is cleared, and only stored
  keys are registered for masking; the refusal text never holds the value in the first place.
- Q: Does a refused line stop a whole import of a key file? → A: No. As today, the good lines are taken and the refused lines
  are named by number and reason code.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A wrong value never replaces the working key (Priority: P1)

A musician has a working Claude key. On the AI settings page (or in the Models panel, or in the Keys panel) they paste
the wrong thing: a key of another AI provider, or the address of the page where keys are made. The program refuses it,
says why, and the working key is still there.

**Why this priority**: today the working key is lost without a warning, and the secret of another company is stored in its
place.

**Independent Test**: store a synthetic working key, enter each wrong value on each route, and look at the store: no write
was made and the old key is unchanged.

**Acceptance Scenarios**:

1. **Given** a stored synthetic Claude key, **When** the person enters any of the 14 wrong values of MG-1300 AC-2 on the
   AI settings page and presses Replace, **Then** the store receives 0 writes, the old key is still stored, and the page
   says that the key was not stored and why.
2. **Given** the same, **When** the value is entered in the Models panel and Save key is pressed, **Then** the outcome is
   the same.
3. **Given** the same value on the clipboard, **When** the person adds a key in the Keys panel, **Then** the key ring
   stores nothing, its ledger gains no key, and the panel says why.
4. **Given** the same value, **When** the person adds or imports it with `studio keys add` or `studio keys import`,
   **Then** the command stores nothing for that value and gives the reason as a code.
5. **Given** a key file with a working account, **When** the person saves the wrong value for that account, **Then** the
   file is unchanged and the panel says why.
6. **Given** any refusal, **Then** no message, status text or log line contains the refused value or a part of it.

### User Story 2 - A wrong value that is already stored is never sent (Priority: P1)

An earlier version of the program may already have stored a wrong value. The next request must not send it.

**Why this priority**: the check at the write does not help a person whose store already holds a foreign key.

**Independent Test**: put each wrong value into the store past the check, start a request and count what is sent.

**Acceptance Scenarios**:

1. **Given** a wrong value in the credential store, **When** a Claude request asks for the key, **Then** it gets none, and
   0 requests leave.
2. **Given** a wrong value under a key ring label, **When** a request asks for the key of that label, **Then** it gets none.
3. **Given** a wrong value in the key file, **When** the file is loaded, **Then** the account is left out and the line is
   named with the reason.
4. **Given** a wrong value in the store, **When** the person opens the AI settings page, **Then** it says that the stored
   key is not usable and offers Replace and Remove.
5. **Given** a wrong value in the store, **When** the person starts an AI request in the studio, **Then** the reason names
   the stored key as not usable; it does not say that no key is stored.

### User Story 3 - The address of the key page is recognised (Priority: P2)

The person copies the address of the page instead of the key, with or without `https://`.

**Why this priority**: nothing secret leaves in this case, but the person reads "key refused" in place of the real cause.

**Independent Test**: enter the old and today's console address, each with and without `https://`, on every route.

**Acceptance Scenarios**:

1. **Given** `platform.claude.com/settings/keys` or `console.anthropic.com/settings/keys`, with or without `https://` and in
   any letter case, **When** it is entered on any route, **Then** it is refused as a web address, with 0 requests.

### Edge Cases

- White space around a right key is trimmed, as before; white space around a wrong value does not hide it.
- A right key of an unknown but plain shape (20 to 512 printable characters, no known foreign prefix) is still accepted.
- The optional token of a compatible server (LM Studio or another HTTPS server) is not a Claude key. It may start with a
  foreign prefix such as `hf_` and is still stored and used.
- A connect attempt that fails after its key was written puts the previous stored value back exactly as it was, even when
  that value would be refused today. It is not used for a request (story 2).
- Another Claude endpoint address does not change the rule: a key of another provider is refused there too.
- A key file with one wrong line: the other lines are used, and the wrong one is named by line number and reason.
- A key found in an old settings file is moved to the store only when it passes the check; the settings file is cleaned
  in both cases, as before.
- The developer's environment variable for a key goes through the same check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The program MUST have one full key shape check for a Claude key: length, characters, known prefixes of other
  providers, and web addresses. Every route that writes or reads a Claude key MUST use it, and no route may keep a weaker
  copy.
- **FR-002**: Every write of a Claude key to a credential store MUST pass through one common write step that runs this
  check first: AI settings page, Models panel, connect dialog, key ring, and the move of a key out of an old settings file.
  The only exception is putting back the previous value after a failed connect. A source check MUST fail when another route
  writes a key to the store around this step.
- **FR-003**: The key ring of the command line (`studio keys add`, `studio keys import`) and the key file (load and save of
  an account) MUST use the same check.
- **FR-004**: After a refusal the old key, the key ring ledger and the key file MUST be byte for byte unchanged.
- **FR-005**: A refusal MUST give its reason: empty, too short, too long, characters not allowed, key of another provider, or
  web address. It MUST NOT contain the value or a part of it.
- **FR-006**: Where a stored key is read for a Claude request (credential store, key ring, key file, developer variable), the
  same check MUST run. A value that fails is not handed to the request, and nothing is sent.
- **FR-007**: Where the program tells the person about the stored key before a request, a stored value that fails the check
  MUST be named as not usable, not as missing.
- **FR-008**: `platform.claude.com`, `claude.com` and `anthropic.com` MUST count as web addresses, as `console.anthropic.com` does.
- **FR-009**: The token of a compatible server MUST keep its own rule (length and characters only).
- **FR-010**: Existing reason codes for length and characters MUST stay as they are; the two new causes get their own codes.

### Key Entities

- **Claude key**: the secret text that a Claude request carries. It is stored under the main name or under a key ring label.
- **Shape reason**: one of empty, too short, too long, bad characters, wrong provider, web address.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each of the 14 values of MG-1300 AC-2 and for today's console address with and without `https://` (16
  values), each write route makes 0 writes and keeps the old key.
- **SC-002**: For each of the 16 values already in a store, 0 requests leave.
- **SC-003**: None of the 16 values, and no part of 8 or more characters of one, appears in any message of a refusal.
- **SC-004**: With the length and character check alone put back (planted fault), the tests of every write route and of the
  read fail.
- **SC-005**: Settings page, Models panel (Save key, and the two saves of an account), connect dialog, Keys panel and command
  line each have at least one test that goes the person's way: fields and buttons of the studio, or the command itself.

## Assumptions

- The wording of the connect dialog (MG-1300) is good; the other routes use the same sentences for the two new causes.
- A value that looks like a Claude key but is not valid is still found only by "Test key" or by the first request. This
  feature checks the shape, not the validity.
- MG-1300 stays as recorded. Its gaps G2 (recovery choices) and G3 (readiness lines) belong to other ids.
- Tests use synthetic values and stores in memory only; the machine's credential store is not opened.
- There is no migration of stored values: a wrong stored value is left in place and named, so that the person decides.
