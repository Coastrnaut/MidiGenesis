# Feature Specification: MG-1305 Field categories in the send preview, and a way to it from a failure notice

**Feature Branch**: `feat/spec-ahead-3` (spec ahead; build branch chosen by the lead)
**Created**: 2026-12-22
**Status**: Draft
**Ledger**: MG-1305 (CAP-0019, musician, R7-G019 privacy/provider). Builds on passed MG-487 (payload inspector), MG-392
(one command per entry point) and MG-400 (notices). Input: "Before sending, compare listed outbound/local field
categories to captured request with seeded identifying metadata. Plant discrepancy between preview and actual
serialized request. || Navigate from active failure notice to dialog on active session. Plant a catalogue-only
registration. || Same active-session handoff entry; user action must open working dialog with correct session. Plant
inaccessible command."

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: documented reversible defaults under the owner's standing authorization (decisions 311 and 323), not owner approvals.

- Q: Which failures count as payload failures that offer the action? → A: Not approved, changed since the preview, refused because the preview's policy refuses, and every privacy-rule refusal (for example raw media); network, provider and budget failures do not (recommended default under the autonomy rule).
- Q: What is "the session" the dialog opens on? → A: The provider session the failed request belonged to (the one named in its notice); its last request is kept in memory only, never saved, so the dialog can show it again.
- Q: Where is the category list shown? → A: In the payload dialog above the body and in the same rendered text the dialog shows, so what is checked is what the musician reads.
- Q: How is a category marked "sent with a value"? → A: Sent categories with nothing in this request are listed as "sent when present: none in this request", so the list never claims a value that is not there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The preview says what leaves and what stays (Priority: P1)

Before a request is sent, the musician opens the send preview. Beside the exact payload it lists, by category, what goes
to the provider (instructions, song facts such as notes and chords, the title or track names when shared) and what stays
on this computer (their user name, the computer's name, file paths, e-mail addresses, keys, a title or track names that
are not shared). What the list says leaves is exactly what the sent request carries.

**Why this priority**: the musician decides to send from this list; a list that says "stays here" while the request
carries it breaks the consent the preview exists for.

**Independent Test**: seed a request with a known user name, computer name, path, e-mail, key, title and track names;
preview it; let it be sent to a recording stand-in; every category listed as staying is absent from the recorded bytes
and every category listed as leaving that had a seeded value is present.

**Acceptance Scenarios**:

1. **Given** seeded identifying details and the default sharing choices, **When** the preview is shown, **Then** user
   name, computer name, paths, e-mails, keys, title and track names are listed as staying on this computer, and none of
   their seeded values appears in the sent bytes.
2. **Given** the musician shares the title, **When** the preview is shown, **Then** the title is listed as leaving and
   the sent bytes carry the (redacted) title.
3. **Given** a preview built with one set of sharing choices and a request serialized with another, **When** the
   request would be sent, **Then** nothing is sent and the musician is told the preview no longer matches.
4. **Given** a request refused by the privacy rules, **When** the preview is shown, **Then** the list still shows the
   categories and the refusal, and nothing can be approved.

---

### User Story 2 - From a failure notice to the payload dialog (Priority: P2)

A send fails because of the payload (not approved, changed since the preview, refused by the privacy rules). The notice
for it offers "Show what would be sent". Choosing it opens the payload dialog for the same session the failure came
from, with that request's preview, so the musician can see and fix the problem.

**Why this priority**: without the handoff the musician has to find the dialog alone, and might open it on another
session's request.

**Independent Test**: fail a send in session A with a payload refusal while session B also exists; choose the notice's
action; the dialog opens, works (can be re-rendered and closed), and shows session A's request.

**Acceptance Scenarios**:

1. **Given** a payload failure notice in the active session, **When** the musician chooses "Show what would be sent",
   **Then** the payload dialog opens for that session's request.
2. **Given** the same action started from the command search, a menu or a shortcut, **When** it runs, **Then** it does
   the same (one command, every entry point).
3. **Given** the action is listed but has nothing behind it, **When** the check runs, **Then** it fails (a listing is
   not a working action).
4. **Given** the action exists but cannot be reached (disabled, hidden or refused) while a payload failure is shown,
   **When** the check runs, **Then** it fails.
5. **Given** the session that failed is no longer open, **When** the action is chosen, **Then** the musician is told
   the session is closed and no dialog opens on another session.

### Edge Cases

- A notice that is not about the payload (for example a network failure) offers no payload action.
- The dialog opened from a notice still sends nothing itself; "Do not send" stays the default.
- Several payload notices of the same session coalesce into one (existing notice rule); the action opens the newest
  request.
- No key ever appears in the list, the dialog or the notice; keys are listed only as a category that stays.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The send preview MUST list each field category of the request as "sent to <destination>" or "stays on
  this computer", covering at least: instructions, song facts, title, track names, user name, computer name, file paths,
  e-mail addresses and keys. A sent category with nothing in this request reads "none in this request". The list is part
  of the rendered preview text the dialog shows.
- **FR-002**: The list MUST be derived from the same sharing choices and privacy rules that build the sent request, so
  that the categories listed as staying are absent from the sent bytes and those listed as sent with a value are present.
- **FR-003**: A request whose serialized bytes differ from the previewed bytes MUST NOT be sent (existing MG-487 rule),
  and the musician is told why.
- **FR-004**: A failure notice caused by the payload (not approved, changed since the preview, refused by the preview's
  policy, or any privacy-rule refusal) MUST offer the
  action "Show what would be sent"; other failure notices MUST NOT.
- **FR-005**: The action MUST be one command reachable from the notice and from the command search, with the same
  checks wherever it starts, and MUST open the payload dialog for the session the failure came from.
- **FR-006**: The failing session's last request is kept in memory only (never saved). When that session is closed, the action MUST say so and open nothing.
- **FR-007**: Nothing in this feature sends a request: the dialog only shows and re-renders; sending still needs the
  musician's approval of the shown bytes.
- **FR-008**: Stored projects, songs and settings MUST read back unchanged; sharing choices keep their stored values.
- **FR-009**: Tests MUST use loopback recording stand-ins with fake keys planted at run time; stand-ins never count as
  real models; no key is read from storage or written to a log.

### Key Entities

- **Field category**: name, where it goes (the destination or this computer), and whether the request carries a value
  for it.
- **Payload failure notice**: the failure code, the session it came from and the offered action.

## Success Criteria *(mandatory)*

- **SC-001**: With seeded details, 0 values of categories listed as staying appear in the sent bytes, and every
  category listed as sent with a seeded value appears (all, out of all).
- **SC-002**: A planted mismatch between preview and serialized request sends 0 requests.
- **SC-003**: From a payload failure notice, the dialog opens for the failing session in 1 action, in 100% of runs.
- **SC-004**: A listed action without a working handler, or an unreachable one, is detected by the check (fails).
- **SC-005**: Zero outbound connections beyond the loopback stand-in and zero real provider requests.

## Assumptions

- The send preview is the MG-487 payload inspector; the notice is an MG-400 provider notice; the action is an MG-392
  command. The notice and dialog parts are studio-window parts and get their own split.
- Categories reuse the privacy rules' existing redaction counts; no new kind of personal data is detected here.
