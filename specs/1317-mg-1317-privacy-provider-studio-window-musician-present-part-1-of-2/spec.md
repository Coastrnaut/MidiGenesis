# Feature Specification: Tell the musician what changed and what was sent (MG-1317, part 1 of 2)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1317-mg-1317-privacy-provider-studio-window-musician-present-part-1-of-2`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1317 (ledger source CAP-0031 rows 1-5, units P-E-0011, P-E-0012, CX012-0071, P-E-0078, P-E-0009; actor
musician; artifact studio window; present; nearest MG-587, MG-471; scheduling group R7-G025), started under owner
decisions 311 and 323. Acceptance (ledger):

- AC-1: announce network mode change connect: message names the network mode change. Test
  `backlog.cap_0031.ac01_announce_network_mode_change_connect`.
- AC-2: announce provider setting reset after corruption: alert names the reset of provider settings. Test
  `backlog.cap_0031.ac02_announce_provider_setting_reset_afte`.
- AC-3: show data destination received: notes, metadata and tool arguments listed per destination (send log screen).
  Test `backlog.cap_0031.ac03_show_data_destination_received`.
- AC-4: show offline role count session headline: status names how many roles ran offline (composer screen). Test
  `backlog.cap_0031.ac04_show_offline_role_count_session_head`.
- AC-5: show pressing AI choice contact provider: the AI choice text says contact happens on this computer after
  connect (start screen). Test `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov`.

Each test must fail on a planted studio where that step is skipped.

**Reading** (smallest testable reading, checked against main):

- AC-1: connecting Claude switches the network mode to "approved remote hosts"; choosing a model on this computer
  switches "offline" to "this computer only". Today both happen without a word. After this feature the studio says
  which mode it changed from and to, once per change.
- AC-2: the stored list of provider profiles can be unreadable (damaged text or an unknown version); the studio then
  quietly uses the offline profile only. After this feature it says so in an alert that names the reset.
- AC-3: nothing today lists what each destination received. The Provider studio's "What was sent" box (the send
  log screen, which today shows per route what was replaced, cut and sent, MG-3799) gains a list "Data sent, by
  destination": per destination (provider and host), how many requests carried
  notes, which song details (metadata such as tempo, key, title, sections, chords) and how many tool arguments, for
  the requests sent in this studio session.
- AC-4: the composer session's finished headline ("Session completed (…): N change(s) await your approval.") gains how
  many of its roles ran offline.
- AC-5: the start screen's "Compose with AI" description says the provider is contacted from this computer, and only
  after the musician connects.

## Clarifications

### Session 2026-12-22

- Q: Where do the mode change and settings reset messages appear? → A: As the studio's accessible alerts (the alert
  center that already announces save, provider and approval events, kind "provider"): shown in the status line,
  announced to screen readers and kept in the alert history; no modal dialog.
- Q: Is a damaged provider profile list overwritten when the studio resets to offline only? → A: No. Reading never
  writes; the stored text stays as it is until the musician connects again, when the normal save replaces it. The
  alert says so ("kept until you connect again").
- Q: Which requests does the "Data sent, by destination" list cover? → A: Every request this studio window hands to
  a provider in this studio session (AI song flow, composer session roles, contextual actions), counted after the
  privacy filter, at the moment it is handed to the provider; not CLI or MCP runs in other processes, not earlier
  sessions.
- Q: When is a role "ran offline" in the session headline? → A: When its last recorded outcome in the session is
  offline (source "offline"), whether by choice or by fallback; mock outcomes count as AI roles marked mock, never
  as offline and never as real models.
- Q: Does the start screen wording change any behaviour? → A: No. Only the description text of the AI choice
  changes; the press still only starts the connection offer (nothing is contacted until the musician accepts).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Network mode changes are announced (Priority: P1)

A musician connects Claude. The studio says "Network mode changed from Offline to Approved remote hosts
(api.anthropic.com)". Choosing a model on this computer from Offline says "Network mode changed from Offline to This
computer only".

**Independent Test**: `backlog.cap_0031.ac01_announce_network_mode_change_connect`.

**Acceptance Scenarios**:

1. **Given** network mode Offline, **When** the Claude connection is saved, **Then** one alert names "Offline" and
   "Approved remote hosts" and the allowed host.
2. **Given** Offline, **When** a local model offer is accepted, **Then** one alert names "Offline" and "This computer
   only".
3. **Given** the mode did not change (already approved remote, a second connect), **Then** no mode alert.
4. **Given** a planted studio that changes the mode without the alert, **Then** the test rejects it.

### User Story 2 - A reset of damaged provider settings is announced (Priority: P1)

**Independent Test**: `backlog.cap_0031.ac02_announce_provider_setting_reset_afte`.

**Acceptance Scenarios**:

1. **Given** a stored provider profile list that cannot be read (damaged text, or a version the studio does not
   know), **When** the studio reads it, **Then** it uses the offline profile only, as today, and one alert says the
   provider settings were reset to offline only because the stored list could not be read, and how to connect again.
2. **Given** no stored list at all (first run), **Then** no reset alert.
3. **Given** a readable list, **Then** no reset alert.
4. **Given** a planted reader that resets without saying so, **Then** the test rejects it.

### User Story 3 - What each destination received is listed (Priority: P2)

**Independent Test**: `backlog.cap_0031.ac03_show_data_destination_received`.

**Acceptance Scenarios**:

1. **Given** requests sent this session to two destinations, **When** the musician opens the Provider studio,
   **Then** "Data sent, by destination" has one row per destination naming its provider and host, the number of
   requests, the number that carried notes and the note count, the song details sent (field names), and the number of
   tool arguments (tool-call inputs and tool results).
2. **Given** a request with no song content (a plain question), **Then** it counts as a request with free text only;
   nothing is hidden.
3. **Given** no request was sent, **Then** the section says nothing was sent this session.
4. **Given** a planted log that drops tool arguments or merges destinations, **Then** the test rejects it.

### User Story 4 - The session headline names offline roles (Priority: P2)

**Independent Test**: `backlog.cap_0031.ac04_show_offline_role_count_session_head`.

**Acceptance Scenarios**:

1. **Given** a finished composer session where 2 of 5 roles ended offline, **Then** the headline says "2 of 5 roles
   ran offline".
2. **Given** none ran offline, **Then** it says "No role ran offline".
3. **Given** a planted headline without the count, **Then** the test rejects it.

### User Story 5 - The AI choice says where and when contact happens (Priority: P3)

**Independent Test**: `backlog.cap_0031.ac05_show_pressing_ai_choice_contact_prov`.

**Acceptance Scenarios**:

1. **Given** the start screen, **Then** the "Compose with AI" description says the provider is contacted from this
   computer and only after the musician connects.
2. **Given** a planted description without either part, **Then** the test rejects it.

### Edge Cases

- AC-1: a change away from a remote mode (disconnect to Offline) is announced the same way; a failed save announces
  nothing (the mode did not change).
- AC-2: the alert appears once per studio session even if the list is read many times.
- AC-3: a destination is the provider label plus host (two models on one host are one destination; a local server on
  127.0.0.1 is its own destination); a refused request (consent, budget, privacy) was not sent and is not listed;
  mock providers are listed as mock, never as a real model.
- AC-4: a role that ran twice counts once, by its last outcome; an offline session (started with no provider, or
  reopened, so nothing is sent) says "All roles ran offline (offline session)."; a session with a provider and no
  offline role says "No role ran offline."
- AC-3 scope: "this studio session" is the run of this studio window (its provider factory is the window's), from
  opening the window to closing it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (AC-1): When the network mode changes, the studio MUST post one provider alert (accessible alert center) naming the mode before and after
  (the product's names: "Offline (no network)", "Local only (this machine)", which also reaches an
  approved local-network server (src/gui/panels.cpp:571-575, src/qt/netpolicy.cpp:185), and "Approved remote providers (HTTPS
  allowlist)") and, for approved remote hosts, the allowed hosts.
- **FR-002** (AC-1): No alert when the mode is unchanged.
- **FR-003** (AC-2): When the stored provider profile list exists but cannot be read, the studio MUST use the offline
  profile only (as today) and post one alert per session naming the reset of provider settings and the way to connect
  again; a missing list is not a reset. Reading never rewrites the stored text: it is kept until the musician
  connects again.
- **FR-004** (AC-3): For every request this studio window hands to a provider in this studio session (AI song flow,
  composer session roles, contextual actions; not other processes), the studio MUST record, per
  destination (provider label and host), what the request carried: notes (count), song details (field names), tool
  arguments (count) and free text; the Provider studio's "What was sent" box MUST list these per destination.
- **FR-005** (AC-3): The record is made from what is actually sent (after privacy filtering), kept in memory for the
  session only, and never holds note values, text or tool argument values, only counts and field names.
- **FR-006** (AC-4): The finished composer session headline MUST name how many distinct roles ended offline out of
  how many ran; a role ended offline when its last recorded outcome is offline; mock outcomes are not offline.
- **FR-007** (AC-5): The start screen's AI choice description MUST say the provider is contacted from this computer
  and only after the musician connects, and keep that offline is always possible. Only the text changes; the press
  behaves as today.
- **FR-008**: Each acceptance test MUST reject a planted studio that skips its step.
- **FR-009**: Tests use mock providers and planted settings only; no network; mocks never count as real models.

### Key Entities

- **Network mode change**: before, after, allowed hosts.
- **Provider settings reset**: reason (damaged text, unknown version, invalid list).
- **Destination record**: provider label, host, mock flag, requests, requests with notes, notes, song detail fields,
  tool arguments, free-text requests.
- **Role outcome count**: roles run, roles ended offline.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of mode changes in the tests give exactly one alert naming both modes; unchanged modes give 0.
- **SC-002**: A damaged list gives exactly 1 reset alert per session; a missing or readable list gives 0.
- **SC-003**: For a planted session of 3 requests to 2 destinations, the listed counts equal the planted counts
  exactly.
- **SC-004**: The headline count equals the planted number of offline roles.
- **SC-005**: Each of the 5 planted skip-the-step studios is rejected (5 of 5).

## Assumptions

- "Send log screen" is the Provider studio's "What was sent" box (MG-3799), which already reports per route what was
  sent this program run; no new window is added. (Corrected at plan from the AI activity view, which reads the song's
  records, not this session's sends.)
- The destination record covers this studio session (FR-005); song files keep their own provider records unchanged.
- "Metadata" means the song details a request shares (tempo, metre, key, title, chords, sections, locks, constraints,
  song sections, track summaries), named as the consent preview names them (MG-2480); note events count as notes.
- Split note: AC-3 is the largest part; if the group runs long, the lead may move it to its own id (Story 3 is
  independent of the others).
