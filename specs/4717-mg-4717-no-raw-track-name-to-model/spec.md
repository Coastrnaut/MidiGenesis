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
- Rules broken: MG-179 (track names withheld unless the person shares them), MG-3551 (only cleaned sent names), MG-4303
  (private marks honoured on every route; `specs/4303-mg-4303-private-marks/spec.md` FR-020, FR-021). In stage 1 of MG-4303 a
  song with any private mark is refused before any send (`full_song_workflow.cpp:622-624`), so the leak of a marked name
  needs a second fault today; this feature makes the formatter safe on its own, so stage 2 ("leave out") cannot reopen it.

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

### Edge Cases

- The window's track name matches exactly one track, but that track's sent name is its alias "track #3": the alias is used.
- The window's track name matches nothing and the song has one track of that role: no guess; the neutral place is used.
- The person shares track names (`PrivacyPolicy::shareTrackNames`): the sent (cleaned, redacted) name of a unique match is
  used as today; a non-unique or missing match still uses the neutral place, never the raw name.
- The draft is not JSON (empty issue list): the single unparsable-draft line carries the same window place and follows the
  same rule (`result_ingestion.cpp:335`).
- A section label: the repair lines name sections by number only (`result_ingestion.cpp:298-301, 333`); no label is added.
- The window's position is unknown (track not in the snapshot at all): the place says "the window's track" without a number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repair-turn lines MUST name the window's track only by the sent name of exactly one matching track of the
  base snapshot. With 0 or 2+ matches they MUST NOT contain the window's raw name.
- **FR-002**: With 2+ matches the window place MUST name the window's own track by its position in the base snapshot,
  counted from 0 ("track at position 3 (counted from 0)"), when the window's track can be identified by its id; otherwise
  "the window's track". With 0 matches it MUST say "the window's track". No other track's name is used in its place.
- **FR-003**: No text built by the full-song window route for a model MUST contain a track name that is not a sent name
  of the base snapshot. This covers the window request's `track` field (`full_song_workflow.cpp:217`), which MUST carry the
  sent name of the window's track, or the neutral place of FR-002.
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
  named ledger id.
- **FR-007**: Each "fixed here" row MUST have a planted test that captures the outbound bytes after the privacy layer and
  finds no raw name.
- **FR-008**: The change of the repair-turn text MUST be versioned: `repairIssueTextSha256` gets its new value, and records
  that cite the old value keep it (experiment records at the cited revision are not rewritten).
- **FR-009**: The neutral-place words of FR-002 are text a model reads, not text the person sees; any new person-visible text
  added by this feature MUST be marked owner wording in the plan and the tests.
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
- **SC-004**: 100% of the audit rows have a decision and a file:line; 0 rows "to be decided".

## Assumptions

- The neutral place uses the track's position in the base snapshot, because the model already sees tracks in that order in
  the score context; it reveals no name.
- Model-bound text written from the model's own earlier words (finding and claim tracks, `result_ingestion.cpp:682-711`) is not
  a new disclosure and is classified safe, provided the program does not swap in the song's name before resending.
- Overlaps: MG-4303 (private marks, routes) owns the route refusal; MG-3551 owns sent names; this feature uses both and changes
  neither contract.
