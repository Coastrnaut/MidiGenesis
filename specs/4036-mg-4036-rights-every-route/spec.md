# Feature Specification: Imported material asks for its send rights on every provider route

**Feature Branch**: `fix/mg-4036-import-rights`
**Created**: 2026-12-22
**Status**: Draft
**MG id**: MG-4036 (extends MG-3449, MG-2530, MG-2356)
**Input**: Ledger scope and acceptance of MG-4036 (AC-1..AC-5), and the lead's brief: list every way a song reaches a
provider, then one common check that all of them pass; an unknown right never counts as given.

## Ways a song can reach a provider (inventory, 2026-12-22)

Every way below was read in the code on main ddf6e82066. "Song material" means anything taken from an opened song: its
notes, its chart or plan text kept with the song, a region payload, or findings computed from its notes.

| # | Way (what the person uses) | Sends song material? | Today's rights check | After this feature |
|---|---|---|---|---|
| W1 | AI actions (Ask, Section edit, Global change) in the AI panel, Claude API, Claude Code CLI or local model | yes | asks once per send (MG-3449) | unchanged; also passes the common check |
| W2 | Contextual AI actions (the region action dialog) on Claude or a local model | yes: the region's notes | none | asks once per song, then the common check |
| W3 | Composer session on an open song (plan text kept with the song, role requests) | yes, when the open song is imported | none | asks once per song, then the common check |
| W4 | `studio critique --critic role --provider local:qwen` (the local model on this computer) | yes: findings of the song's notes | none | refused unless `--send-rights-confirmed` is given for an imported song |
| W5 | `studio critique s5a` with `--song` | possibly: it sends an MGL plan file. The compiler never marks a plan with an import source, and a plan made from an imported file with `mgl decompile` no longer says it was imported (reader 2026-12-23) | none | cannot ask today; declared `unmarked-plan`, listed by the source check, named in the notice; MG-4320 adds the mark |
| W6 | The song-workspace MCP host (`midigenesis_ws_mcp --workspace DIR`), whose client is an AI that reads the song's notes | yes | none | refuses to start for an imported song unless `--send-rights-confirmed` is given, and refuses each request while a head imported after its start is not covered |
| W7 | Compose with Claude or a local model, the brief editor's Create | no: the brief and the model's own plan only | n/a | declared "no opened song"; the common check passes |
| W7a | The AI song flow's generation (reader finding 2026-12-22) | possibly: it runs through the composer session, whose plan compile reads a guard from the open song (`padBassGuardFor(&doc_->comp())`), so nothing proves that no part of the open song reaches a request | none | asks as W3 does when the open song is imported (kept on purpose: no test can show the request free of the open song) |
| W8 | The song factory: Run page, Factory Ask, factory command line (Claude Code CLI) | no: pool briefs and prompt sheets only | n/a | declared "no opened song" |
| W9 | Connection checks (Provider Studio check, Models "Test", batch status check) | no: fixed check text | n/a | declared "no opened song" |
| W11 | The older MCP server `midigenesis_mcp --root DIR` (workspace.open_project, score.notes and every tool on an opened project) | possibly: it opens only the `.mgl` plans under its roots (src/mcp/workspace.cpp listProjects), and such a plan carries no import mark, so a plan decompiled from an imported file reaches the connected AI unmarked (reader 2026-12-23) | none | cannot ask today, as W5: declared `unmarked-plan`, listed by the source check, named in the notice; MG-4320 adds the mark |
| W10 | Studio command-line provider commands (role tasks, album bible, mgl, auto, provider send), the workbench, the full-song workflow, the older `midigenesis` command line | no real provider: mock, replay or offline only, or no provider at all | n/a | unchanged; nothing leaves the machine |

Every real provider connection (Claude API, Claude Code CLI, a local server) is made only through the one provider
chain, so the common check sits there and every way passes it (FR-004).

## Clarifications

### Session 2026-12-22

- Q: Does an AI action's per-send Yes (W1) confirm the whole song for later sends on W2 or W3? → A: No. It covers that
  one request only, as in MG-3449; W2 and W3 ask on their own the first time.
- Q: When does the composer session ask? → A: Once per song, before the session's first send (when a session starts on
  an imported open song); a session that sends nothing asks nothing.
- Q: Where is the GUI's confirmation line written? → A: In the studio's per-user data folder (the folder that holds its
  provider records), file `send-rights.jsonl`, before the first send.
- Q: Where do the command line (W4, W5) and the MCP host (W6) record the confirmation? → A: One `mg.send_rights/1` line
  on standard error before the first send (the command's log); the command's JSON result also names it.
- Q: Does the common check refuse a request whose song material is missing altogether? → A: No. A request without
  material is one of the declared ways that send no opened song (W7..W9); the source check (FR-011) proves that every
  file building such a request either attaches material or carries the declaration.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One question per imported song, on every way that sends it (Priority: P1)

A person opens a song they imported from a MIDI file or a song text and uses a way that sends its material: a contextual
AI action or a composer session. Before the first send for that song the studio asks: "This song was imported from a
file. Do you have the right to send it to <the AI named>?" The answer is No unless the person chooses Yes. On Yes the
answer is written down with the song's identity, and later sends of the same song in this run of the program are not
asked again. On the command line and in the MCP host the person gives the same answer with the flag
`--send-rights-confirmed`.

**Why this priority**: it is the promise of the feature (AC-1): imported material never leaves the machine on any way
without the person saying they may send it.

**Independent Test**: with a stand-in provider (no network) and an imported song, run a contextual AI action and
answer Yes: the stand-in receives the request once and one `mg.send_rights/1` line names the song's identity. Run a
second action on the same song: no second question, one more send.

**Acceptance Scenarios**:

1. **Given** an imported song and a connected AI, **When** the person starts a contextual AI action, **Then** the rights
   question is shown before anything is sent, apart from the connection's consent question.
2. **Given** the person answered Yes for this song, **When** they start another contextual action or a composer session
   step on it, **Then** no question is shown and the send goes ahead.
3. **Given** an imported song, **When** `studio critique --critic role --provider local:qwen` runs without
   `--send-rights-confirmed`, **Then** it stops with `studio.consent.send_rights_unconfirmed` (exit 8) before any
   connection, and nothing is sent or recorded.
4. **Given** the same command with `--send-rights-confirmed`, **When** it runs against a stand-in local server, **Then**
   the request is sent once and one confirmation line is recorded with the song's identity.
5. **Given** an imported song, **When** the MCP host is started for it without `--send-rights-confirmed`, **Then** it
   does not start (exit 2, `send.rights_unconfirmed`) and no tool can read the song.

---

### User Story 2 - A confirmation covers one song only (Priority: P1)

The person confirmed song A. They open imported song B and use any way that sends it. B is asked about on its own; A's
Yes never lets B be sent.

**Why this priority**: AC-2; a grant tied to the connection (as MG-2530 recorded it) let every later imported song
through.

**Independent Test**: confirm song A, then send B with the same stand-in: the question appears for B, and when B's
question is answered No the stand-in records zero calls for B.

**Acceptance Scenarios**:

1. **Given** song A confirmed, **When** song B is sent, **Then** the rights question is asked for B.
2. **Given** a request that carries song B's material, **When** it reaches the provider chain with only A confirmed,
   **Then** it is refused with `send.rights_unconfirmed` and the stand-in is not called.
3. **Given** song A imported and confirmed in a workspace in the studio window, **When** song B is imported (File >
   Import MIDI, Open project, a song text or the library) into the same workspace, **Then** B is asked about, and No
   sends nothing; an edit of A is not asked about again, and Undo back to A uses A's Yes (reader finding 2026-12-22).

---

### User Story 3 - A connection grant is not a rights confirmation (Priority: P1)

The person has an "Always allow" grant for the Claude API or a local server. It covers sending their own songs. It
never covers an imported song: without the song's own confirmation the send is refused.

**Why this priority**: AC-3.

**Independent Test**: record a persistent network grant (with or without the older MG-2530 rights statement), then send
an imported song's request through the consent gate with no song confirmation: it is refused with
`consent.rights_required` and the stand-in records zero calls; through the full provider chain it is refused with
`send.rights_unconfirmed` before the consent gate.

**Acceptance Scenarios**:

1. **Given** a persistent network grant and no song confirmation, **When** an imported song's request is sent through
   the consent gate, **Then** it is refused with `consent.rights_required`.
2. **Given** the same, **When** it is sent through the provider chain, **Then** it is refused with
   `send.rights_unconfirmed` and no layer below the check runs.

---

### User Story 4 - The person's own songs send exactly as before (Priority: P1)

A song the person made in MidiGenesis is sent on any way with no question, and the request bytes, the call records and
the consent records are the same as before this feature.

**Why this priority**: AC-4.

**Independent Test**: the existing route tests for own songs pass with unchanged expected bytes; a stand-in records the
same request text as before.

**Acceptance Scenarios**:

1. **Given** an own song, **When** it is sent on W1..W9, **Then** no rights question is shown and no confirmation line
   is written.
2. **Given** an own song, **When** a request is built, **Then** its text, call record and consent record are
   byte-identical to the bytes before this feature.

---

### User Story 5 - Refusal sends nothing and nothing is resent (Priority: P2)

The person answers No, closes the question, or leaves out the flag. Nothing is sent, the panel or command says why, and
nothing is sent later by itself.

**Why this priority**: AC-5.

**Acceptance Scenarios**:

1. **Given** the rights question for a contextual action, **When** the person answers No, **Then** the action ends with
   `send.rights_declined`, the stand-in records zero calls and no confirmation line is written.
2. **Given** a refused send, **When** the person does nothing more, **Then** nothing is sent again; a new action asks
   again.

### Edge Cases

- An imported song edited in MidiGenesis is still imported (its import source stays in the song), so it is still asked.
- A song whose `source` is set to a value other than the two import kinds is treated as imported material of an
  unknown origin: it is asked, never sent as the person's own (an unknown right never counts as given).
- A song whose material cannot be read when a request is built (the version cannot be loaded) is never sent: the way
  refuses with its own existing load error.
- A confirmation that names another song, an older statement version, or nothing at all is not a confirmation.
- The confirmation line cannot be written (disk full, folder read-only): the send is refused with
  `send.rights_record_failed` and nothing is sent.
- The MG-1060 study marking `source.rights = owned-shareable` is not a send confirmation.
- A confirmation lasts for the run of the program (or the one command, or the one MCP host). After a restart the person
  is asked again; no saved file grants it.
- AI actions (W1) keep their own question per send; a song confirmed through W2 or W3 does not skip W1's question, and
  W1's per-send Yes also counts as the song's confirmation for that one request in the common check.
- Create (W7) sends no song notes: no question, as in MG-3449.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every request built from an opened song MUST carry the song's material: its origin (own, or the import
  source) and its identity (the song's workspace id when the way holds the song workspace, else the hash of its notes).
  The material is never sent, never shown to the model and never part of a request hash.
- **FR-002**: A song is imported material when its `source` is `smf-import`, `song-text-import` or any other non-empty
  value; only a song with no `source` is the person's own.
- **FR-003**: One shared rule MUST decide every send: own material passes; imported material passes only when this run
  holds a confirmation for the same song identity, origin and statement version. The AI action transports (W1) apply
  the same rule with their MG-3449 per-send confirmation for the request's own text (checkSend) before their route,
  so their chain requests are declared "checked by" that transport (FR-011). Anything else is refused with
  `send.rights_unconfirmed`.
- **FR-004**: The provider chain that every real connection uses MUST apply the rule of FR-003 before its first layer,
  so no adapter, budget, journal or consent layer runs for a refused request.
- **FR-005**: The consent gate MUST refuse an imported request without a song confirmation with
  `consent.rights_required`, whatever network grant is recorded; the MG-2530 rights statement on a network grant no
  longer counts as a confirmation on its own. Inside a provider chain the chain check (FR-004) refuses first with
  `send.rights_unconfirmed`, so such a request never reaches the gate; AC-3's `consent.rights_required` is the gate's own
  code where the gate is used on its own (the composer session adds one).
- **FR-006**: W2 and W3 MUST ask the person once per song per run before the first send (default No, Escape and closing
  count as No, an accessible name, no new shortcut); on Yes they write one `mg.send_rights/1` line with the song identity to
  `send-rights.jsonl` in the studio's per-user data folder and hold the confirmation for the run; on No they refuse with `send.rights_declined` and send nothing.
- **FR-007**: W4 MUST refuse an imported song with `studio.consent.send_rights_unconfirmed` (exit 8, the studio
  command line's consent family) before any connection unless the person gives `--send-rights-confirmed`; with it they write one confirmation line on standard error before the first send, name it in
  the result, and send.
- **FR-008**: W6 MUST check the head of every branch of the bound song (archived ones included) when it starts; if any is imported or cannot be read, it
  starts only with `--send-rights-confirmed`, and it then writes one confirmation line per imported head to its log. It
  MUST check the heads again before every request: an imported head that the start's confirmation does not cover
  refuses that request with a JSON-RPC error naming `send.rights_unconfirmed` and the reason (a version this host did
  not write), and nothing of the song is served; so does a head that can no longer be read, unless one was unreadable
  and confirmed at start. A version the host writes itself from the confirmed song (`song.propose`, an applied merge or
  promotion) is covered by the same confirmation, recorded where the write succeeds, never by comparing notes (reader
  findings 2026-12-22).
- **FR-009**: If a confirmation line cannot be written, the way MUST refuse with `send.rights_record_failed` and send
  nothing.
- **FR-010**: No way MAY resend a refused request by itself, or switch to another route or provider in its place. The
  composer session keeps its existing announced behaviour for a refused connection: its status says "Offline: ... nothing
  is sent" with the refusal code, and it runs on the offline engine, which sends nothing.
- **FR-011**: A source check MUST list every source file that builds a provider chain or sends through one, starts an
  MCP server for a connected AI, or sends through the studio host's local model, and fail when such a file neither
  attaches song material nor carries a declaration with its reason: that it sends no opened song, or that it hands out
  only song plans, which carry no import mark today (`unmarked-plan`, W5 and W11). It MUST list every `unmarked-plan`
  way with its reason, and it MUST find a planted way, server or command without a declaration.
- **FR-012**: The privacy notice's `send_rights` line (MG-2356) MUST say that every way that sends an imported song (from
  a MIDI file, a MusicXML file or a song text) asks first, and no more than that: it MUST name the gap in plain words,
  that a song plan made from an imported file with `mgl decompile` no longer carries the note that it was imported, so
  the ways that read song plans (W5, W11) cannot ask for it (lead ruling C, 2026-12-23; MG-4320 closes it).
- **FR-013**: For the person's own songs, request text, call records and consent records MUST stay byte-identical, and
  stored projects MUST replay unchanged.
- **FR-014**: A confirmation MUST cover one import only. Every import in the studio window (File > Import MIDI, Open
  project, a song text, the library, a recovered journal) gives imported material a fresh import mark (32 random hex
  characters) kept in the window's memory only, by score hash: it is never written into the song, so it is in no
  request, export, project file or MIDI file, and every song (own or imported) saves byte for byte as before. A
  confirmation covers the same song key, origin and import mark. A version seen before in this run keeps its mark. A
  version not seen before takes the current mark only when it comes from an edit of the song shown (an edit, a
  preview, an accepted stored candidate, preview or plan: the AI action's own result counts as an edit); reached any
  other way (opening or reopening the song, Undo, Redo, restore, a branch switch, a merge or promotion, another
  program's version) it gets a fresh mark, so the person is asked once more and never covered by another import's Yes
  (reader findings 2026-12-22, after a restart; lead ruling: in doubt the program asks once more). Material with no mark (another process, such as the MCP host or the command line)
  cannot be told apart and is covered only at the exact score it was confirmed for. Every non-empty `source` counts as imported, including
  `musicxml-import` (musicxml_import.cpp) (reader finding 2026-12-22).

### Key Entities

- **Song material**: origin (own, or an import source) and song identity; travels with a request, never sent.
- **Song confirmation**: the person's Yes for one song in one run: song identity, origin, statement version, way, time.
- **Confirmation line** (`mg.send_rights/1`): the record of a Yes; holds the song identity, origin, statement, route and
  time, never notes, request text or keys.
- **Way declaration**: the line in a source file that says the way sends no opened song, and why.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the automated tests, 0 imported requests reach a stand-in provider without a confirmation for their own
  song, on each of the ways W1..W6 that sends song material (6 of 6 refuse).
- **SC-002**: A confirmation for song A lets 0 requests for song B through.
- **SC-003**: With a persistent network grant and no song confirmation, 0 imported requests are sent.
- **SC-004**: Own songs: 0 changed request bytes and 0 changed expected outputs in the existing route tests.
- **SC-005**: Planting out the check on any one way, or the chain check, or a way's declaration, makes a named test
  fail (one planted fault per way; tasks.md names each fault and its test).

## Assumptions

- A confirmation per song per run is the conservative reading of "asks before its first send"; remembering it across
  restarts would need a durable per-song grant and is left out.
- The workspace song id identifies a song across its edits; a song known only by its score is identified by the
  hash of its notes, so an edit asks again. W5 and W11 read MGL plans, which never carry an import source (implementation
  finding, 2026-12-22). A plan decompiled from an imported file is therefore not recognised (reader 2026-12-23); the
  notice names this gap and MG-4320 adds a mark that survives in the plan.
- The MCP host may open the song read-only, so its confirmation line goes to its log (standard error), not into the
  song folder.
- Tests use stand-in providers and stand-in local servers only: no real model, key or network, no spend.
- No metric, CHART profile or registry row changes (decision 325).
