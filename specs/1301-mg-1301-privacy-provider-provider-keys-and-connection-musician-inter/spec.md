# Feature Specification: One key ring, a choice of local models and a saved routing table (MG-1301)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1301-mg-1301-privacy-provider-provider-keys-and-connection-musician-inter`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1301 (source CAP-0015; units codex-wave-010:185, R-IDEA-44231, R-IDEA-40608:res1, NA-0782, R-IDEA-6251;
actor musician; no predecessors; nearest MG-590, MG-488, MG-485), started under owner decisions 311 and 323. AC-1:
choose among several loaded local models (the musician can select the second loaded model). AC-2: let connect use the
key ring (a connection made without the paste-key check reads key-ring keys). AC-3: key changes made in the studio's keys
panel appear in the studio keys listing (fail: the panel writing a separate store the command line never reads). AC-4:
the command-line key ring and the studio's one saved API key are reconciled. AC-5: the studio edits and saves the role
routing table (fail: edit shown but not persisted).

Name notes: AC-5 says "rule-8 extension of passed MG-485", but the role routing table is MG-484's (MG-485 is the budget
ledger); this spec follows the acceptance text (the routing table). Shared with: MG-1302 (session-only key, the same
connect area) and MG-1303 (connect dialog and error notices); MG-1300 (key-format guard, passed) and MG-1321 (same-cell
retry on the key ring) are read, not changed.

## Background

The studio has two places for Claude keys. The connect dialog (MG-587) saves one key under one secure-store entry. The
key ring (MG-871/872) keeps up to five labelled keys with caps in the secure store plus a ledger file, and is managed by
the `studio keys` commands and the studio's keys panel. Today the studio's sends and its connection check read only the
one saved key: a musician who keeps keys only in the ring sees "no Claude key is stored". The keys panel finds the
ledger through the running application's data folder, while the command line builds the same path by hand, so the two
can disagree. When the local model server reports several loaded chat models, the studio offers only the first one. The
role routing table (MG-484) is read from the settings but nothing in the studio saves an edit to it.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: When both the ring and the one saved key hold a usable key, which does a send use? → A: The ring's active key
  (with its caps and announced rollover); the one saved key is used only when the ring has no usable key. The choice is
  announced once per connection as "Claude key: ring <label>" or "Claude key: saved key". Nothing switches silently
  between them during a connection.
- Q: Does saving one key in the connect dialog add it to the ring? → A: No. The two stores stay separate and are both
  listed: `studio keys list` shows a `saved_key` entry (present or absent, never its text) beside the ring rows.
- Q: Which loaded models are offered? → A: Every loaded chat model the server reports, in the server's order; the
  first stays the default, and the musician can pick any other by its id. Embedding and not-loaded models are never offered.
- Q: Where is the routing table saved? → A: In the same per-user settings group that is read today (`routing`, version
  1); a save writes the whole table at once and is read back before it reports success.
- Q: Which parts are studio-window work? → A: The model picker, the keys panel wiring and the routing editor in the
  studio window are GUI splits (new ids in the studio window slot). This feature delivers the shared rules, the
  settings and service functions they call, the command-line listing and the tests.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pick the second of several loaded local models (Priority: P1)

The musician runs a local model server with two chat models loaded. The studio lists both, the first preselected, and
the musician picks the second; the provider settings then name the second model with its own loaded context length.

**Why this priority**: AC-1; offering only the first model forces the musician to unload models in the server.

**Independent Test**: a planted model list with two loaded chat models, one not-loaded model and one embedding model;
the offers are exactly the two loaded chat models in order, and choosing the second by id gives settings for it.

**Acceptance Scenarios**:

1. **Given** a server list with loaded chat models A then B, **When** the offers are read, **Then** they are [A, B]
   with A as the default.
2. **Given** those offers, **When** the musician chooses B, **Then** the provider settings name B, its endpoint and
   B's loaded context, and nothing is sent to either model.
3. **Given** a choice of an id that is not a loaded chat model (embedding, not loaded, unknown), **When** it is
   applied, **Then** it is refused with `detect.not_offered` and the settings are unchanged.
4. **Given** a server with one loaded chat model, **When** offers are read, **Then** behaviour equals today's single
   offer (old route).

---

### User Story 2 - Sends and the connection check use the key ring (Priority: P1)

The musician keeps keys only in the ring. Opening the studio's Claude route (without pasting a key again) finds the
ring's active key, announces which key is used, and its sends go through the ring's caps and announced rollover.

**Why this priority**: AC-2; the ring is otherwise invisible to the studio.

**Independent Test**: planted secure store and ledger: ring keys only, saved key only, both, neither; the resolved key
source is ring, saved key, ring, none respectively, and no request is sent while resolving.

**Acceptance Scenarios**:

1. **Given** a ring with an active usable key and no saved key, **When** the Claude route resolves its key, **Then**
   the source is the ring's active label and the announcement names it.
2. **Given** a ring whose keys are all exhausted, removed or without a stored secret, and a saved key, **When** the
   route resolves, **Then** the saved key is used and announced as such.
3. **Given** neither, **When** the route resolves, **Then** it reports "no Claude key is stored" (as today) and nothing
   is sent.
4. **Given** no ring ledger file at all (older installs), **When** the route resolves, **Then** it behaves exactly as
   today with the saved key (old route).

---

### User Story 3 - Keys panel and command line see one ring (Priority: P1)

The musician adds, caps or removes a key in the studio's keys panel, then runs `studio keys list`: the listing shows
the same labels, caps and states.

**Why this priority**: AC-3; two silent stores would make caps and rollovers disagree.

**Independent Test**: for each platform's environment, the panel's ledger path and the command line's default ledger
path are the same file; a ring changed through the panel's operations on that path is listed by the command line.

**Acceptance Scenarios**:

1. **Given** the same user environment, **When** the panel and the command line compute the ledger location, **Then**
   both give the same file.
2. **Given** a key added and a cap changed through the panel's operations, **When** `studio keys list` runs, **Then**
   it lists that label with that cap.

---

### User Story 4 - The one saved key and the ring are reconciled (Priority: P2)

The musician saved one key in the connect dialog and also uses the ring from the command line. The listing shows both,
and the rule of User Story 2 says which one a send uses.

**Why this priority**: AC-4.

**Independent Test**: planted saved key plus ring; the listing has a `saved_key` entry marked present and the ring rows;
neither store was changed by listing or by resolving.

**Acceptance Scenarios**:

1. **Given** a saved key and two ring keys, **When** `studio keys list` runs, **Then** the output has
   `saved_key.present = true`, `saved_key.used = false` and both ring rows, with no key text anywhere.
2. **Given** the dialog saves a new key, **When** the ring is read, **Then** it is unchanged; **Given** a ring key is
   added, **When** the saved key is read, **Then** it is unchanged.

---

### User Story 5 - Edit and save the role routing table (Priority: P2)

The musician routes the "bass" role to a local profile and the default to offline, saves, and reopens the studio: the
table holds the edit.

**Why this priority**: AC-5; an edit that is shown but lost misroutes later requests.

**Independent Test**: apply edits through the routing save service on a planted settings file, reopen the file, read
the table back: equal to the edited table.

**Acceptance Scenarios**:

1. **Given** a table, **When** a role edit and a default edit are saved, **Then** a fresh read of the settings returns
   the edited table.
2. **Given** an invalid edit (unknown role, offline-only role routed to a provider, bad profile id), **When** it is
   saved, **Then** it is refused with the MG-484 code and the stored table is unchanged.
3. **Given** settings without a routing group (older installs), **When** read, **Then** the default table (all offline)
   is returned as today.

### Edge Cases

- A ring ledger that cannot be read (corrupt): the route reports `keyring.ledger_corrupt` and does not fall back to the
  saved key silently; the musician sees the reason (no silent switch).
- The ring's active key loses its secret between resolution and send: the send fails with the ring's existing
  credential-missing refusal (MG-871 behaviour, covered by its tests); nothing is resent.
- Local server list changes between offer and choice: the choice is checked against the list read at choice time.
- More than one chat model with the same display name: offers are told apart by id.
- A routing save that fails to write or reads back different: reported with `routing.save_failed`; the table in memory
  is not shown as saved.
- Mock transports and mock providers are labelled mock and never count as a real connection.
- The environment variable the ledger location is built from (for example the local application data folder or the
  home folder) is missing: the location is refused with `keyring.no_location`; neither the panel nor the command line
  guesses another folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The local detection MUST give every loaded chat model as an offer, in the server's order, the first as
  default; models that are not loaded, not chat, or have an invalid id are never offered.
- **FR-002**: Choosing an offer by model id MUST produce the same provider settings as today's single offer for that
  model; an id that is not offered is refused with `detect.not_offered` and changes nothing. Choosing sends nothing.
- **FR-003**: The studio's Claude key source MUST be resolved by one rule: the ring's active usable key (usable, not
  exhausted, not removed, its secret stored) first, else the one saved key, else none; the result names its source and
  carries its announcement text. Showing the announcement once per connection is done by the studio window (GUI split).
- **FR-004**: A ring source MUST be usable to send through the ring's caps and announced rollover (MG-871 rules
  unchanged), and no switch between ring and saved key may happen during a connection. This feature supplies the
  resolved source and its credential; wrapping the studio's sends and keeping the source fixed per connection is
  delivered by the route-wiring GUI split (plan, Splits).
- **FR-005**: Without a ring ledger file, the key source MUST be the saved key exactly as before (old route); a corrupt
  ledger MUST be reported, not skipped.
- **FR-006**: The keys panel and the command line MUST locate the ring ledger through one shared location rule, so both
  read and write the same file for the same user environment.
- **FR-007**: `studio keys list` MUST add a `saved_key` entry with `present` and `used` (true when the resolution rule
  would pick it), never key text; listing and resolving change no store.
- **FR-008**: Saving one key in the connect dialog MUST NOT change the ring, and ring changes MUST NOT change the saved key.
- **FR-009**: A routing table edit MUST be validated with the MG-484 rules, saved whole, and read back before success is
  reported; a refused or failed save leaves the stored table unchanged.
- **FR-010**: No key text is read into, written to or logged by any listing, announcement, ledger or settings entry of
  this feature; tests make zero outbound connections (planted lists, in-memory secure stores, mock transports).

### Key Entities

- **Local model offer**: one loaded chat model with its loaded context and derived parameters.
- **Claude key source**: ring (with label) | saved key | none, plus the announcement text.
- **Ring ledger location**: the one per-user file the panel and the command line share.
- **Saved-key entry**: present / used flags of the connect dialog's one key in the keys listing.
- **Routing table**: MG-484 table (default, roles, tasks) saved as one settings value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a planted list of 2 loaded chat models, the musician can select the second one in 100% of runs, and
  0 non-loaded or embedding models are offered.
- **SC-002**: Across the 4 planted store combinations, the resolved key source matches the rule in 4 of 4, with 0
  requests sent.
- **SC-003**: For each supported platform environment, the panel and the command line resolve the same ledger file
  (0 mismatches), and a panel-made change is listed by the command line.
- **SC-004**: No planted key text appears in any listing, announcement, ledger, settings file or log (0 matches).
- **SC-005**: A saved routing edit survives reopening in 100% of runs; refused edits leave the stored table identical.

## Traceability

- AC-1 → User Story 1, FR-001, FR-002, SC-001. AC-2 → User Story 2, FR-003..FR-005, SC-002. AC-3 → User Story 3,
  FR-006, SC-003. AC-4 → User Story 4, FR-007, FR-008, SC-004. AC-5 → User Story 5, FR-009, SC-005. Privacy → FR-010.
- Each test also runs its ledger failure plant: the second model not offered (AC-1), only the single stored key read
  (AC-2), the panel writing a different ledger file (AC-3), the listing without the saved-key entry (AC-4) and an edit
  kept only in memory (AC-5); each plant must make its test fail.

## Assumptions

- The studio-window parts (model picker list, wiring the route to the resolved source, the routing editor) are GUI
  splits; this feature provides the functions they call and proves them with tests.
- On Linux the command line has no secure key store for the ring today (`studio.host.no_key_store`); this feature makes
  the ledger location agree there too, and the listing reads it read-only. A Linux ring secret store is out of scope.
- Owner rules apply unchanged: offline by default, consent before the first call, no silent fallback, no automatic resend.
