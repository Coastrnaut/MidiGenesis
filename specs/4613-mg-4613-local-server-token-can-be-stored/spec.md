# Feature Specification: A local server token can be stored

**Feature Branch**: `spec/t1-c` (spec folder `specs/4613-mg-4613-local-server-token-can-be-stored`)

**Created**: 2026-12-24

**Status**: Draft

**Input**: MG-4613, research R158 row 265 (C:/GIT/MidiGenesis-tmp/research-r/R158/result.tsv): the local connection reads
a bearer token from the credential store under `MidiGenesis/compatible-token/<host>:<port>` (src/qt/localserver.cpp:111,
:117) and Remove local connection deletes it (src/qt/ai_account.cpp:63-77), but no product code writes that target and no
settings field takes a token, while docs/guides/ai-composer.md:1097-1100 says "store the token in the provider settings".
Of the scope's two ways (add the field, or fix the text) this spec takes the field (lead decision, reversible: the
documented capability is what a person with LM Studio's "Require Authentication" needs); every new text it shows waits
for the owner's yes, and if the owner declines the texts, the fallback is the doc fix under Documentation.

## How it stands on main (2026-12-31)

Only step A is taken over: the checked write, the move and remove rules, the sending rule and the masking. No field on the page stores a token yet; the field and its texts (step B) wait for the owner. Main has a fourth credential store since then, the one in memory for an own profile (MG-5234); it makes the same check. The answer "the store can't say whether a token is left" (MG-5041) isn't on main: such a token counts as still stored. A token under 8 characters is masked only where the request that used it names it, not in other texts of the program.

## Clarifications

### Session 2026-12-24

Answered with the recommended defaults (autonomous run, lead brief 2026-12-24; each a reversible lead decision).

- Q: Add the field or only fix the guide? → A: Add the field; the guide's promise is the useful one. If the owner declines
  the new texts, the doc-only fallback (Documentation) is made instead.
- Q: What can be built before the owner's yes on the texts? → A: The parts without new text: the validated write and the
  refusal codes (FR-002, FR-003 codes), the move/remove rule (FR-004 without its text), the send-only-to-that-server rule
  (FR-006) and masking (FR-007), all behind no visible control. The field and every new text (FR-001, the FR-003..FR-005
  texts) are built only after the yes.
- Q: May a token be stored for a non-loopback address? → A: Only over https; plain http is allowed for loopback only
  (TLS rule of the constitution).
- Q: What does Save with an empty field do? → A: It keeps the stored token. Removing it is Remove local connection, or a
  change of host or port.
- Q: Is a token moved when the address changes? → A: No. It is removed with a note; the person types it again for the new
  server, so a token never reaches a server it was not typed for.

### Session 2026-12-26

Answered from research's review (JPEND AA.md, MG-4779; XNN.md, MG-4058) and the lead's order; each reversible.

- Q: How long may a token be, and who checks it? → A: 1 to 512 characters from `!` to `~`, checked in the write and again
  in every credential store. The 20 characters of a Claude key do not count for a token: a server of one's own may use a
  short one. (Before: 1 to 4096, while the stores refused under 20 and over 512.)
- Q: What goes first when a new token replaces an old one? → A: The new one is stored and read back; only then is the old
  one deleted.
- Q: What is saved when the new token cannot be stored? → A: At the same address the other fields, as before. At another
  address nothing: the old connection stays whole, because its token would otherwise belong to no saved address.
- Q: Are localhost, 127.0.0.1 and [::1] on one port one server? → A: Yes for deleting: Remove local connection deletes the
  token under all three names, or a token that was "deleted" would still be sent after another spelling. Finding a token
  under all three names is MG-4058.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Store a token for the local server (Priority: P1)

A person runs LM Studio with "Require Authentication". On the AI settings page, in the local server section, they type the
server's token in a hidden field and press Save local connection. The token is stored in the computer's credential store
under the target for that server's host and port, never in the settings file, and every later request to that server
carries it as `Authorization: Bearer`.

**Why this priority**: without it such a server answers 401 and the local connection cannot be used; the guide promises
the field.

**Independent Test**: with an in-memory credential store and a stand-in loopback server, type a token, save, and see the
store's entry and the next request's header; the settings file holds no token.

**Acceptance Scenarios**:

1. **Given** the local address `http://127.0.0.1:1234/v1`, **When** the person types a token and saves, **Then** the store
   holds it under `MidiGenesis/compatible-token/127.0.0.1:1234`, the settings file does not contain it, and the field is
   emptied.
2. **Given** a stored token, **When** the studio sends to that server, **Then** the request carries
   `Authorization: Bearer <token>` and no request to another host or port carries it.
3. **Given** a stored token, **When** the page is opened again, **Then** the field is empty and the page says that a token
   is stored, without showing it.
4. **Given** a stored token, **When** the person saves with the field left empty, **Then** the stored token is unchanged.

---

### User Story 2 - Remove or move the token (Priority: P2)

A person removes the local connection, or changes its address to another server. The token of the old server does not
stay behind or travel to the new one.

**Why this priority**: a token is a credential; one left for a server the person no longer uses, or sent to another, is a
leak.

**Independent Test**: store a token, change the address's host or port and save, and see the old target removed and no
token sent to the new server; Remove local connection removes it (as today).

**Acceptance Scenarios**:

1. **Given** a token for `127.0.0.1:1234`, **When** the person saves the address `http://127.0.0.1:8080/v1` with the
   field empty, **Then** the old target is removed and requests to port 8080 carry no token.
   **When** they type a new token with it and the credential store refuses it, **Then** the old address and its token stay.
2. **Given** a token stored under `localhost`, `127.0.0.1` or `[::1]`, **When** the person presses Remove local connection for
   any of the three on the same port, **Then** none of the three targets holds a token, and "deleted" is said only then.
3. **Given** the same host and port with another path, **When** the person saves, **Then** the token stays.

---

### User Story 3 - A token is never sent in clear to another computer (Priority: P1)

A person enters a token for an address on another computer over plain `http`. Nothing stores it, because the token would
cross the network unencrypted.

**Why this priority**: the offline-first rules require TLS for anything that leaves the computer.

Reader note (T1C-R, 2026-12-24): the page's local connection accepts loopback addresses only today
(src/qt/ai_account.cpp:81-82, `local.endpoint`), so through the page a token is always for this computer and the TLS
refusal cannot be reached there. The rule lives in the one validated write (FR-003) so that any other caller of that write
is held to it; scenario 2 is checked on that write, not on the page.

**Acceptance Scenarios**:

1. **Given** the address `http://192.168.1.20:1234/v1` on the page, **When** the person types a token and saves, **Then**
   the address is refused as today (`local.endpoint`), nothing is stored and the old address and token stay.
2. **Given** the validated write called with `http://192.168.1.20:1234/v1`, **Then** nothing is stored and the result is
   `cred.token_needs_tls`; called with `https://llm.example.org/v1`, the token is stored under
   `MidiGenesis/compatible-token/llm.example.org:443`.

---

### Edge Cases

- A token with a space, a line break, a character outside `!` to `~` or more than 512 characters: refused with `cred.token_invalid`, nothing
  stored, the old token kept.
- A token with spaces around it: trimmed before it is stored.
- The credential store cannot be written (locked keyring, no Secret Service on Linux): refused with the store's code, the
  text masked, the old token kept; at the same address the other fields are still saved, at another one nothing is.
- The store reports success but does not hold the token afterwards: treated as a failed write (`cred.write_failed`).
- The old token cannot be deleted after the new one was stored: the new one is used, and the result names the old target.
- Two programs may listen on one port, one on 127.0.0.1 and one on [::1]. Each spelling keeps its own stored token, and
  a token goes only to the spelling it was stored for; nothing leaves this computer either way.
- No local address is saved yet: the field is disabled until an address is saved.
- The token appears in a server's error text: it is removed from every error and log text, as today.
- A test connection ("Test" or Detect) after saving uses the stored token for that server only. Detect probes
  `127.0.0.1:<port>` for each port it tries and sends a stored token only to the port it was stored for (as today,
  src/qt/local_detect.cpp:311-312 with `compatibleTokenTarget(base)`, src/gui/ai_settings_page.cpp:401); it never sends a
  token to another port or host, and never the typed, unsaved field.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The local server section of the AI settings page MUST offer one hidden-entry field for the server's token,
  enabled only when a local address is saved; its label, accessible name and description are new texts and **wait for the
  owner's yes** (proposed: label "Server &token (optional):", accessible name "Local server token", description "Only if
  your server requires a token. It is kept in the computer's credential store for this address, never in the settings
  file, and sent only to this server.").
- **FR-002**: Save local connection with a non-empty field MUST store the trimmed token in the credential store under
  `compatibleTokenTarget(<saved address>)` before the field is cleared, through one validated write that registers the
  value for masking; the settings file MUST NOT hold the token.
- **FR-003**: A token has 1 to 512 characters from `!` to `~`, without spaces; the write and every credential store MUST make
  this same check for a token's target, and the 20-character minimum stays for Claude keys only. Any other token MUST be
  refused (nothing stored, old token kept) with `cred.token_invalid`, and also when the address is plain `http` to a host that is not
  loopback (`cred.token_needs_tls`). The status texts for these refusals are new and **wait for the owner's yes**
  (proposed: "Token not stored: a token has 1 to 512 characters, without spaces or special letters. The old token is
  kept." and "Token not stored: this address is on another computer without https, so the token would travel unencrypted.
  Use an https address."). The page accepts loopback addresses only today, so it cannot show the `cred.token_needs_tls`
  text; that text is proposed only for a later caller that can, and need not be built with step B.
- **FR-004**: Saving with an empty field MUST leave the stored token unchanged. Saving an address whose host or port
  differs from the old one MUST remove the old target's token (and say so); the token is never moved to the new target.
  When a new token is typed, it MUST be stored and read back before any old one is removed; when that fails, nothing is
  removed, and a save at another address changes nothing. localhost, 127.0.0.1 and [::1] on one port are one server: a
  change between them removes nothing until a new token is stored. Remove local connection MUST delete the token under
  each of these names and say "deleted" only when none is left.
  The confirmation texts ("Token stored for <host>:<port>." and "The token for <host>:<port> was removed because the
  address changed.") are new and **wait for the owner's yes**.
- **FR-005**: The page MUST say whether a token is stored for the saved address without showing any part of it; this text
  is new and **waits for the owner's yes** (proposed: "A token is stored for this address." / "No token is stored for this
  address.").
- **FR-006**: The local connection MUST read the token from that target (as today, `makeCompatibleTokenSource`) and send
  it only in requests to that host and port. Detect MUST send a stored token only to the host and port it was stored for
  (unchanged: it looks the token up per probed address) and none to any other port it probes. *(reader T1C-R,
  2026-12-24: the earlier "Detect MUST send none" contradicted the code, local_detect.cpp:311-312, and no task changed it;
  keeping today's rule lets Detect find a server that requires a token.)*
- **FR-007**: Every stored token MUST be masked in error texts, logs and the call records, as the Claude key is.
Documentation (no FR: no product behaviour, so no plant; checked by reading): docs/guides/ai-composer.md:1097-1100 names where the field is (the AI settings page, local server
  section) and the https rule; the Models panel text in provider_studio.cpp:465 stays true ("read ... when configured").
  If the owner declines the new texts of FR-001..FR-005, this doc change alone is made instead: the guide says the token is read
  when present but no field stores it today, and the message of a server that asks for a token (local_detect.cpp, "Add it in
  the AI settings.") stops naming a field that does not exist (proposed, **waits for the owner's yes**: "The local server
  requires a token. MidiGenesis can't store one yet; turn off the requirement in the server or use another server.").

Rules kept: offline by default (saving a token contacts nobody); no automatic resend; no silent switch to another
provider; the token is never part of a request body, a stored project, a portable archive or a transcript; raw reply
text is never stored unless transcripts are on (this feature stores none).

### Key Entities

- **Token target**: `MidiGenesis/compatible-token/<host>:<port>`, lower-case host, the scheme's default port when none
  is given (as `compatibleTokenTarget` today).
- **Stored token**: the trimmed secret, in the platform credential store (Windows Credential Manager, Secret Service,
  Keychain), never in settings.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After saving a token, 1 of 1 requests to that server carries it and 0 requests to any other host or port do.
- **SC-002**: The settings file and every log written during the test contain 0 occurrences of the token.
- **SC-003**: 3 of 3 refusal cases (invalid, plain http off loopback, store error) store nothing and keep the old token, at the same and at
  another address.
- **SC-004**: After an address change of host or port, 0 tokens remain under the old target.
- **SC-005**: Each FR's plant (tasks.md) turns its named test red.

## Assumptions

- "The Models panel" of the acceptance line is the AI settings page's local server section, where Remove local
  connection already removes the token (src/gui/ai_settings_page.cpp:144); the Provider Studio's Models text only reads.
- 512 characters are enough for a local server's token and keep a pasted file out of the store; the stores already had
  this limit.
- The credential stores of all three platforms already exist (include/midigenesis/qt/credentials.h); no new store.
- Tests use the in-memory store and a stand-in loopback server; no network, no live provider.
