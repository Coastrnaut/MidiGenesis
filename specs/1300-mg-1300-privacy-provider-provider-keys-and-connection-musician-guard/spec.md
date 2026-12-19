# Feature Specification: Provider key and connection guards

**Feature Branch**: `feat/g002-privacy` (group branch; spec folder `1300-mg-1300-privacy-provider-provider-keys-and-connection-musician-guard`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1300 Privacy/provider: provider keys and connection, musician: guard. AC-1: Mock
unavailable Linux keyring; offer offline/local recovery; verify filesystem contains no pasted canary after quitting.
Plant plaintext settings fallback. AC-2: Submit wrong-provider synthetic value and console URL; typed key-format error;
count zero calls including model lookup. Plant error after contacting endpoint. AC-3: List ambiguous models, then
return invalid plan despite successful listing. Compare displayed connection and plan-validation statuses; require
separate consent before test generation."

## Context

The one-step connect (MG-587) lets a musician paste a Claude API key: the key's shape is checked locally, the model
list is fetched, the key is stored in the platform's secure store (Windows Credential Manager; on Linux the desktop
keyring, MG-989; on macOS the Keychain) and the connection is shown. Three gaps remain. When the desktop keyring is
unavailable the musician gets an error but no way forward, and nothing proves that the pasted key never lands in a file
instead. A key of another provider, or the console page address pasted by mistake, passes the local shape check and is
sent to the model list. And a successful model list is the only status shown, so it can read as if the AI were ready
although the first plan it returns is invalid, and a test generation could start on the connect consent alone.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: What counts as a web address? → A: A value containing "://", or starting (any letter case) with "www." or with a
  host name of the Claude console or API ("console.anthropic.com", "api.anthropic.com",
  "claude.ai").
- Q: Does the wrong-value check also apply where the studio checks a key without connecting (the dialog's Save)? → A:
  Yes: the same local check is used by the dialog and by the connect, so both refuse the same values before sending.
- Q: Is the plan-check reason shown in full? → A: Only the checker's first reason code (for example "plan.mgl") is
  shown and recorded; the plan text and the reply are never kept in the status.
- Q: Which files are searched for the canary after quitting? → A: Every file under the folder that holds the settings
  and consent files of the run (recursively), as raw bytes; the search fails the check on any match.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No keyring: the key is never written to a file, and the way forward is offered (Priority: P1)

On a desktop without a reachable keyring, the musician pastes a key and connects. The key cannot be saved; the studio
says so and offers to work offline or to use a local model. After the studio quits, no file it wrote contains the key.

**Why this priority**: a key in a plain file is the worst privacy failure of this area.

**Independent Test**: the connect runs with a mock keyring that answers "unavailable", settings and consent files in a
fresh folder; afterwards every file in that folder is searched for the pasted canary key.

**Acceptance Scenarios**:

1. **Given** an unavailable keyring, **When** the musician connects with a valid-shaped canary key, **Then** the
   connect fails with the storage error, nothing is committed (rollback), and the offered recovery is exactly "work
   offline" and "use a local model".
2. **Given** the failed connect, **When** the studio's objects are closed (quit), **Then** no file in the settings and
   consent folder contains the canary key.
3. **Given** a planted store that, when the keyring refuses, writes the key into the settings file, **Then** the search
   finds the canary and the check fails.

### User Story 2 - A wrong value is refused before anything is sent (Priority: P1)

The musician pastes a key of another AI provider, or the address of the console page instead of the key. The studio
says what is wrong in plain words and contacts nothing, not even the model list.

**Independent Test**: a counting mock model list; synthetic wrong-provider values and console addresses are submitted.

**Acceptance Scenarios**:

1. **Given** a synthetic key of another provider, **When** it is submitted, **Then** the result is the key-format
   error with the reason "wrong provider" and the model list was called 0 times.
2. **Given** a console page address (with or without the scheme), **When** it is submitted, **Then** the result is the
   key-format error with the reason "address, not a key" and 0 calls.
3. **Given** a planted connector that only checks the value after fetching the model list, **Then** the counter shows
   a call and the check fails.
4. **Given** a Claude-shaped synthetic key, **Then** the model list is called as before (no regression).

### User Story 3 - Connection and plan validity are shown apart; test generation needs its own consent (Priority: P1)

The model list succeeds but is ambiguous (several equally new models of the chosen line); the first plan the model
returns is invalid. The studio shows "connected" for the connection and "invalid" for the plan check, separately, and
names the ambiguity. A test generation does not start until the musician gives a separate consent for it.

**Independent Test**: a listing with tied models, then an invalid plan reply checked by the plan checker.

**Acceptance Scenarios**:

1. **Given** two equally ranked models of the selected line, **When** the listing succeeds, **Then** the connection
   status says connected, names the selected model and states the tie and how it was broken.
2. **Given** an invalid plan reply after the successful listing, **Then** the plan-check status reads "invalid" with
   the checker's first reason code while the connection status still reads connected; neither is shown as the other.
3. **Given** the connect consent only, **When** a test generation is requested, **Then** it is refused for missing
   generation consent; with the separate consent and a valid plan check it is allowed; with an invalid plan check it is
   refused.

### Edge Cases

- A value with surrounding spaces is trimmed before the checks (as today).
- A locked keyring gives the same recovery offer as an unavailable one.
- The recovery offer never includes saving the key elsewhere.
- A listing with one newest model is not ambiguous; retired models never count.
- A plan check that has not run reads "not checked"; it never inherits the connection status.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the key cannot be stored in the secure store, the connect MUST fail with nothing committed and MUST
  offer exactly two recoveries: work offline and use a local model.
- **FR-002**: The key MUST never be written to settings, consent records, profiles or any other file, including after
  a storage failure.
- **FR-003**: The local key check MUST refuse, before any request, a value that carries a known other-provider key
  prefix (reason "wrong_provider") or is a web address (reason "url", as defined in Clarifications), with the key-format error and a plain message
  that never repeats the value.
- **FR-004**: The connection status and the plan-check status MUST be separate values with separate texts; a successful
  listing MUST leave the plan check "not checked" until a plan is checked.
- **FR-005**: A listing whose selected model ties with another listed, non-retired model on lifecycle, release date
  and line MUST be reported as ambiguous, naming the tied models and that the provider's list order decided.
- **FR-006**: A test generation MUST require its own consent, separate from the connect consent, a successful listing
  and a plan check that is not invalid.

### Key Entities

- **Key shape issue**: none, empty, too short, too long, bad characters, wrong provider, url.
- **Recovery offer**: work offline, use a local model.
- **Provider readiness**: listed, selected model, ambiguity (tied models), plan check (not checked, valid, invalid with
  reason code), generation consent.

## Success Criteria *(mandatory)*

- **SC-001**: With the keyring unavailable, 0 files contain the pasted canary after quitting; the plaintext plant is
  found.
- **SC-002**: Wrong-provider values and console addresses cause 0 model-list calls; the post-contact plant shows 1.
- **SC-003**: With an ambiguous listing and an invalid plan, the two statuses differ and a test generation is refused
  until separate consent is given and the plan check is not invalid.

## Assumptions

- The keyring mock is the MG-989 Secret Service backend seam; the same policy runs on every platform.
- Known other-provider prefixes: sk-proj-, sk-svcacct-, sk-or-, AIza, gsk_, xai-, hf_, pplx-. A plain "sk-" without
  "ant" is not refused (older synthetic keys use it).
- "Quitting" is closing the commit port, consent store and connector objects; the search covers the folder holding the
  settings and consent files.
- Every provider in the checks is a scripted mock (model list, keyring, plan reply); a mock never counts as a real
  model or a real connection.
- Plan validity uses the existing plan checker (MG-452/MG-625); this item does not change it.
