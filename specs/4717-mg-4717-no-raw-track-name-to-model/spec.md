# Feature Specification: No raw track name in text sent to a model

**Feature Branch**: `spec/high-4716-4717` (ledger id MG-4717, spec folder `specs/4717-mg-4717-no-raw-track-name-to-model`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4717 (reserve; HIGH PRIVACY, second-read sheet 48, MG-3817; allocation note
`C:/GIT/MidiGenesis-tmp/alloc-after-q.md:1035`). The repair turn of the full-song window route must never fall back to the
song's own track name; audit every other raw track or section name in text bound for a model.

## Background (facts at main b75329331c)

- The repair turn of the full-song window route (MG-3817, switched on by `FullSongOptions::repairTurnLocation`,
  `src/orchestration/full_song_workflow.cpp:833-834`) builds its issue lines with `formatRepairIssueLines`
  (`src/orchestration/result_ingestion.cpp:330-345`). The window's place names the track as
  `track.size() == 1 ? names.at(track.front()) : window.track` (`result_ingestion.cpp:332-334`): when the window's name
  matches no track or two or more tracks of the base snapshot, the song's own name is written into the line.
- `window.track` is the reference song's own track name (`full_song_workflow.cpp:136`, `w.track = t->name`), while the lines
  are built against the base snapshot `b.envelope.score` (`full_song_workflow.cpp:834`). A name the snapshot does not have
  (0 matches) is also missing from the privacy layer's alias list, which is built from the same snapshot
  (`SongScopedProvider`, `include/midigenesis/ai/privacy.h:133-139`, `songTrackAliases`).
- The privacy layer replaces withheld names in text only when they have at least 3 characters, and leaves out later
  duplicates of a name (`include/midigenesis/ai/privacy.h:80-90`). A 2-character name, or a name not on the list, reaches the
  model as written. A name with control characters is sent uncleaned, which MG-3551 forbids
  (`include/midigenesis/ai/sent_names.h:1-3, 19-20`: only cleaned sent names go into a request).
- The entry's own place already does the right thing: `entryPlace` names the track only when exactly one track matches and
  otherwise leaves the track out (`result_ingestion.cpp:304-309`).
- The same raw name is also the `track` field of every window request (`windowRequestText`,
  `full_song_workflow.cpp:214-235`, `j["track"] = w.track` at :217).
- Shared names cut before the person's redaction (added by the lead, 2026-12-25): a sent track name is redacted with a
  default `PrivacyPolicy{}` and then cut to 64 bytes (`src/ai/consent/sent_names.cpp:19-22` and `:26-30`,
  `kMaxSentTrackNameBytes`). The person's listed secrets and personal terms are applied only later, over the whole request
  (`sanitizeRequest`, `src/ai/consent/privacy.cpp:374-404`), and personal terms are replaced only as whole words
  (`replaceTerm`, `privacy.cpp:44-58`). When the person shares track names (`shareTrackNames`, `privacy.cpp:387` gives no
  aliases), a personal term that crosses byte 64 leaves the cut name as a fragment ("...Rosal") that no longer matches, so it
  is sent. `nameForProvider` itself redacts before it cuts (`privacy.cpp:141-144`); the second, shorter cut is the fault
  (from MG-3551 FR-003). When names are withheld, the cut name is aliased too (`privacy.cpp:304-316`), so that case is safe.
- Rules broken: MG-179 (track names withheld unless the person shares them), MG-3551 (only cleaned sent names), MG-4303
  (private marks honoured on every route; `specs/4303-mg-4303-private-marks/spec.md` FR-020, FR-021). In stage 1 of MG-4303 a
  song with any private mark is refused before any send (`full_song_workflow.cpp:622-624`), so the leak of a marked name
  needs a second fault today; this feature makes the formatter safe on its own, so stage 2 ("leave out") cannot reopen it.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (lead decision, reversible), the conservative option on
privacy.

- Q: How does the repair turn find the window's own track when two tracks share its name? → A: The window place carries the
  window track's stable id (taken where the window is planned, `full_song_workflow.cpp:136`); the formatter looks the id up in
  the base snapshot and names that track by its sent name only if its name is unique there, else by its position counted from
  0. With no id match it says "the window's track". The name string is never used as the fallback.
- Q: Should the person's "share track names" setting let the raw name through in the repair turn? → A: No. Sharing allows the
  cleaned, redacted sent name of a unique match (as the score context does); a raw, uncleaned or non-unique name is never sent.
- Q: Should the window request's `track` field (`full_song_workflow.cpp:217`) change too, although it is not the reported line?
  → A: Yes, in this feature: it carries the same raw name to the same model on the same route. For unique plain names the sent
  name equals the song's name, so those request bytes are unchanged (SC-003).
- Q: What happens to audit rows on other routes that also write a raw name (for example the lane list of chart repair or the
  name list of concurrent realisation)? → A: This feature fixes the full-song window route and the shared formatters in
  `result_ingestion.cpp`. A row on another route that can send a raw name with no privacy layer in front is recorded with a
  proposed follow-up and listed for the lead to allocate (one new id for the group), not silently left. A route whose content is
  the person's own chart text (names are part of the content and MG-4303 refuses marked songs) is classified safe with that reason.
- Q: Does changing the repair text break comparisons with experiment records that used MG-3817? → A: The new text gets a new
  `repairIssueTextSha256` value; the experiment record field `repair_turn_text_sha256` (`tests/tools/real_validation.cpp:5108-5110`)
  carries it, so runs with the old and new text are told apart and never pooled. Research is told before the change lands.
- Q: Where is the person's policy applied before the cut, given that the request builders and the answer reader do not know
  it? (added by the lead) → A: In the privacy layer, which holds the policy: when names are shared, it recomputes each song
  track's sent name with the person's policy applied before the cut (and a word-boundary cut), replaces the default-policy sent
  name with it in the request, as it does for aliases, and maps it back in the answer. The request builders and
  `SentTrackNames` stay policy-free, so the way back from an answer is the same on both sides.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The repair turn never names a track by its own name (Priority: P1)

A person runs a full song with an AI model and has not shared track names. A window's first draft is rejected and the
program asks the model to repair it. Whatever the song's tracks are called (two tracks with the same name, a track renamed
since the window was planned, a very short name, a name with odd characters), the repair text names the window's track by
the name the model was sent for it, or by a neutral place, never by the song's own name.

**Why this priority**: this is the leak itself: a withheld or private name leaves the machine.

**Independent Test**: run the window route with a scripted model that rejects the first draft, over songs with each planted
name, capture the bytes the provider receives after the privacy layer, and search them for the planted names.

**Acceptance Scenarios**:

1. **Given** a song with two tracks both named "Velvet", **When** the repair turn for one of them is sent, **Then** the
   outbound bytes contain no "Velvet" and the window line names the track as "track at position N (counted from 0)".
2. **Given** a window planned for track "Harbour" that is renamed "Quay" in the base snapshot, **When** the repair turn is
   sent, **Then** neither "Harbour" nor "Quay" is in the outbound bytes.
3. **Given** a track named "Jo" (2 characters, never replaced by the privacy layer), **When** the repair turn is sent,
   **Then** "Jo" as a whole word is not in the outbound bytes; the line uses the sent name.
4. **Given** a track whose name holds a line break and a control character, **When** the repair turn is sent, **Then** the
   outbound bytes hold the cleaned sent name (MG-3551) and no line break from the name.
5. **Given** a song with exactly one track of that name and plain names, **When** the repair turn is sent, **Then** the line
   is unchanged from today (the sent name), so existing golden lines for that case stay as they are.

---

### User Story 2 - A private-marked track's name is never sent (Priority: P1)

A person marks a track private (MG-4303). No request about the song is sent; and if a later stage lets a route leave marked
parts out, the repair formatter still never writes the marked track's own name.

**Why this priority**: MG-4303 promises private marks on every route; the formatter must not depend on the route's refusal.

**Independent Test**: plant a song with a private-marked track named "Secret Choir"; run the window route; expect zero sends
and no "Secret Choir" in any captured byte, record or log line bound for a model; call the formatter directly on that song and
expect no "Secret Choir" in its lines.

**Acceptance Scenarios**:

1. **Given** a song with a private-marked track, **When** the full-song window route starts, **Then** it is refused before any
   send (as today, `full_song_workflow.cpp:624`) and the scripted provider counts zero requests.
2. **Given** the same song, **When** `formatRepairIssueLines` is called with that track's window, **Then** no line contains the
   track's own name.

---

### User Story 3 - Every other model-bound name is accounted for (Priority: P2)

The lead and research can read one table listing every place where a track or section name is written into text bound for a
model, each with its decision: fixed here, safe (and why), or handed to another ledger id.

**Why this priority**: the same fault can exist elsewhere; an audit closes the class, not one line.

**Independent Test**: the table exists in the feature's research notes; every row cites file:line at the audited revision; a
test covers each "fixed here" row.

**Acceptance Scenarios**:

1. **Given** the audit table, **When** a reviewer opens each cited line, **Then** each row's decision matches the code.
2. **Given** a row marked "fixed here", **When** its test runs with planted names, **Then** no raw name is in the outbound bytes.

### User Story 4 - A shared name never carries a fragment of a private word (Priority: P1)

A person shares track names but lists a personal term (for example a name) to keep private. A long track name has that term
across the 64-byte limit of a sent name. The request carries no fragment of the term.

**Why this priority**: a fragment of a person's private word leaves the machine, against the person's own list.

**Independent Test**: a track name of more than 64 bytes with the personal term "Rosalind" starting at byte 60; sharing on,
personal terms {"Rosalind"}; capture the outbound bytes after the privacy layer; none of "Ros", "Rosa", "Rosal", "Rosali",
"Rosalin", "Rosalind" appears (case-insensitive) where the name is written; a model answer naming the sent form maps back to the
track.

**Acceptance Scenarios**:

1. **Given** the planted name and policy, **When** any request naming that track is sent, **Then** the outbound bytes contain
   no prefix of 3 or more characters of the term at the cut.
2. **Given** a listed secret that crosses byte 64, **When** the request is sent, **Then** no part of the secret is in the bytes.
3. **Given** a name of at most 64 bytes, or no personal terms, **When** a request is sent, **Then** the bytes are unchanged
   from today.

### Edge Cases

- The window's track name matches exactly one track, but that track's sent name is its alias "track #3": the alias is used.
- The window's track name matches nothing and the song has one track of that role: no guess; the neutral place is used.
- The person shares track names (`PrivacyPolicy::shareTrackNames`): the sent (cleaned, redacted) name of a unique match is
  used as today; a non-unique or missing match still uses the neutral place, never the raw name (Clarifications).
- The draft is not JSON (empty issue list): the single unparsable-draft line carries the same window place and follows the
  same rule (`result_ingestion.cpp:335`).
- A section label: the repair lines name sections by number only (`result_ingestion.cpp:298-301, 333`); no label is added.
- The window's position is unknown (track not in the snapshot at all): the place says "the window's track" without a number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repair-turn lines MUST name the window's track only by the sent name of exactly one matching track of the
  base snapshot. With 0 or 2+ matches they MUST NOT contain the window's raw name.
- **FR-002**: The window place MUST identify the window's track by its stable id. If that id is in the base snapshot and its
  name matches exactly one track, the line uses its sent name; if the name matches 2+ tracks, the line names it by its position
  in the base snapshot, counted from 0 ("track at position 3 (counted from 0)"); if the id is not in the snapshot, the line says
  "the window's track". No other track's name and never the name string of the window is used in its place.
- **FR-003**: No text built by the full-song window route for a model MUST contain a track name that is not a sent name
  of the base snapshot. This covers the window request's `track` field (`full_song_workflow.cpp:217`), which MUST carry the
  sent name of the window's track, or the neutral place of FR-002, and the `task` field (`full_song_workflow.cpp:216`), whose key
  is built from the lowercased track name (`:143`, `:98-104`), which MUST be built from those same words. The internal window
  key used by the plan and the records is unchanged.
- **FR-004**: The rule MUST hold whether or not a privacy layer sits between the route and the provider, and whether or not
  the person shares track names: the formatter is safe on its own.
- **FR-005**: A song with any private mark MUST still be refused before any send on this route (MG-4303 stage 1, unchanged),
  and the formatter MUST NOT write a private-marked track's own name in any line, also when called directly.
- **FR-006**: The audit MUST list every place in the product source where a track or section name is written into text,
  JSON or tool results bound for a model, at least: `result_ingestion.cpp:332-334, 451, 544, 553, 647, 682-711`;
  `full_song_workflow.cpp:217`; `chart_repair.cpp:92, 211`; `concurrent_realisation.cpp:191`; the `track` fields of
  `context_compression.cpp:399`, `critique_iteration.cpp:595`, `critique_check_guard.cpp:133`, `durable_critique.cpp:40, 310`,
  and every prompt builder found by a search of `src/`. Each row MUST carry one decision: fixed here, safe (unique sent name;
  replaced by a privacy layer that is on that route; not model-bound; or the name is the model's own words), or handed to a
  named ledger id. Rows on other routes that can send a raw name without a privacy layer are listed as a proposed follow-up
  for the lead to allocate (see Clarifications).
- **FR-007**: Each "fixed here" row MUST have a planted test that captures the outbound bytes after the privacy layer and
  finds no raw name.
- **FR-008**: The change of the repair-turn text MUST be versioned: `repairIssueTextSha256` gets its new value, the experiment
  record field `repair_turn_text_sha256` carries it, records that cite the old value keep it (not rewritten), and runs with
  different values are never pooled.
- **FR-009**: The neutral-place words of FR-002 are text a model reads, not text the person sees; any new person-visible text
  added by this feature MUST be marked owner wording in the plan and the tests.
- **FR-011**: A sent track name MUST be cut only after the person's own policy (listed secrets, personal terms) has been
  applied to the whole name, and the cut MUST fall on a word boundary, so no fragment of a secret or personal term crosses the
  cut. An answer that names the track by this sent form MUST lead back to the same track. Names of at most 64 bytes and songs
  without listed terms send the same bytes as today.
- **FR-010**: The core stays Qt-free; no network, no new provider path, no change to what is sent when names are unique and plain.

### Key Entities

- **Window place**: the section number, the window's track (sent name or neutral place) and the bar range of one window.
- **Sent name**: the cleaned name a request uses for a track (MG-3551), or its `<role> <n>` alias after the privacy layer.
- **Audit row**: file:line, what name is written, where it goes, decision, test or handed-to id.

## Success Criteria *(mandatory)*

- **SC-001**: For each of the 5 planted songs (duplicate name, renamed track, 2-character name, control-character name,
  private-marked track), 0 occurrences of a planted raw name in the captured outbound bytes.
- **SC-002**: The private-marked song gives 0 requests to the provider.
- **SC-003**: For a song with unique plain names, the repair lines are byte-identical to today's.
- **SC-005**: With the planted 70-byte name and the term across byte 64, 0 fragments (prefixes of 3+ characters) of the term
  in the outbound bytes; 1 of 1 model answers naming the sent form maps back to the track.
- **SC-004**: 100% of the audit rows have a decision and a file:line; 0 rows "to be decided".

## Assumptions

- The neutral place uses the track's position in the base snapshot, because the model already sees tracks in that order in
  the score context; it reveals no name.
- Model-bound text written from the model's own earlier words (finding and claim tracks, `result_ingestion.cpp:682-711`) is not
  a new disclosure and is classified safe, provided the program does not swap in the song's name before resending.
- Overlaps: MG-4303 (private marks, routes) owns the route refusal; MG-3551 owns sent names; this feature uses both and changes
  neither contract.
