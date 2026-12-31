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
  are built against the base snapshot `b.envelope.score` (`full_song_workflow.cpp:843`). A name the snapshot does not have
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
  the base snapshot and names that track by its sent name only if its name is unique there (reviewer addition 2026-12-25: and
  the sent name has 3+ characters and the track has no private part, FR-002), else by its position counted from 0. With no id match it says "the window's track". The name string is never used as the fallback.
- Q: Should the person's "share track names" setting let the raw name through in the repair turn? → A: No. Sharing allows the
  cleaned, redacted sent name of a unique match (as the score context does); a raw, uncleaned or non-unique name is never sent.
- Q: Should the window request's `track` field (`full_song_workflow.cpp:217`) change too, although it is not the reported line?
  → A: Yes, in this feature: it carries the same raw name to the same model on the same route. For unique plain names the sent
  name equals the song's name, so the `track` field bytes are unchanged (SC-003); the `task` field changes for every window (see
  the J4717 revision below).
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
  track's sent name with the person's policy applied before today's cut (only for names that are cut; no word-boundary cut, see
  FR-011's reviewer note), replaces the default-policy sent
  name with it in the request, as it does for aliases, and maps it back in the answer. The request builders and
  `SentTrackNames` stay policy-free, so the way back from an answer is the same on both sides.

### Session 2026-12-25 (J4717 revision)

Revision after the outside judge J4717 (`C:/GIT/MidiGenesis-tmp/research-r/J4717/report.md`, verdict "not ready") and the
lead's brief. Autonomous run: each answer is a documented default (lead decision, reversible, the conservative option on privacy).

- Q: How is the request's `task` field built, given that a key made from the name (`keyName`, lowercase with `_` for every other
  character) is never matched by the privacy layer, which counts `_` as part of a word? → A: Never from a name. The sent `task`
  is always `track<i>@<from>-<to>`, where `i` is the position of the window's track in the base snapshot counted from 0, or
  `track@<from>-<to>` when the window's track is not in the base snapshot. This holds for unique plain names too, so the `task`
  bytes change for every window (SC-003 keeps only the lines and the `track` field byte-identical). The internal window key
  (`StudyWindow::key`, used by the plan, the records and batching) is unchanged and never sent.
- Q: How is "no raw name or fragment" checked, so that a name joined with `_` (as in `song_for_greta`) is not missed? → A: Two
  checks over the captured bytes, raw and JSON-escaped, case-insensitive: (1) whole words where a word boundary is any character
  that is not a letter or a digit (so `_` separates words: `greta` in `song_for_greta` counts); (2) in every field derived from a
  name (`task`, `track`, the window place of each issue line, every sent or safe form of a track), a plain substring search for
  the name and, for a protected term or secret, each of its prefixes of 3 or more characters. In addition the `task` field must
  match `track` followed by optional digits, `@`, digits, `-`, digits (`^track[0-9]*@[0-9]+-[0-9]+$`).
- Q: Which sent names does the policy-first safe form (FR-011) cover? → A: Every track whose default sent name is a cut form:
  the numbered form of MG-3551 (`src/ai/consent/sent_names.cpp:26-30`), which cuts the cleaned name to 64 bytes less the
  ` #<id>` ending, so a name of 59-64 bytes that is not plain (for example with a control character) is cut too, not only names
  over 64 bytes. A 62-byte name with a control character and the term across the cut is planted.
- Q: How do the planted names reach the full-song window route, given that the route writes its own reference with
  `gen::composeSong` (`src/orchestration/full_song_workflow.cpp:627`) and its base snapshot is a copy of it (`studySkeleton`,
  `:80-84`; base at `:658`)? → A: The route takes no planted names, so the planted tests drive the route's own request builders
  (`windowRequestText`, `formatRepairIssueLines`, and `checkWindowDraft`, whose lines reach the `planFeedbackTurn`) on planted base
  snapshots and send every attempt through the route's own provider chain (`SongScopedProvider`, then `PrivacyFilteredProvider`
  or none, then a capturing provider), exactly as the route's job does (`full_song_workflow.cpp:711-762`). The route itself is
  covered by the existing real-route tests (`fullsong.repair_turn_location` and the other `fullsong.fsd_*` cases), which prove the
  id lookup and SC-003 on the composed reference; the marked-song refusal runs on the real route (US2). No test seam is added.
- Q: Does the consent preview show what is sent, and what happens to a recorded plan approval (decision 201) when the bytes
  change? → A: The preview MUST show the bytes that are sent: it is built through the same privacy layer with the request's song
  tracks, so it shows the safe form; implement checks the preview path and, if one is built without the song tracks, fixes it
  here or lists it in the audit. Under decision 201 a send whose bytes differ from an approved cell is refused; the changed
  `task` field and the safe forms therefore make sends approved before this change refuse, which is the intended safe
  direction (a new plan approval is needed), and is stated in Assumptions.

### Session 2026-12-25 (J4717b re-check)

Revision after research's re-check (`C:/GIT/MidiGenesis-tmp/research-r/J4717/report-b.md`, verdict "nearly ready") and the
lead's brief. Autonomous run: documented defaults (lead decision, reversible, the conservative option on privacy).

- Q: With names shared, does a listed personal term joined to other words with `_` (a track named "Song_for_Greta", term
  "Greta") stay in the sent bytes, given that the personal-term pass counts `_` as part of a word (`privacy.cpp:43, 53-54`)?
  → A: No; fixed here (FR-012). The personal-term pass treats `_` as a word boundary, like every other character that is not a
  letter or a digit. The alias pass (MG-179/611) is unchanged. Bytes change only where a listed term touches a `_`.
- Q: May an audit row carry more than one decision (for example "safe here, follow-up elsewhere")? → A: No. Each row carries
  exactly one decision from FR-006's closed list; a site with two paths is split into one row per path. A caller-supplied test
  or experiment seam that no product route sets is added to the closed list of safe reasons.
- Q: Do AS3 and SC-001 cover the tool-use arm's tool results (`critiqueClientTools`, `full_song_workflow.cpp:786-790`), which
  can carry a unique short sent name such as "Jo" that the alias pass does not replace? → A: No. AS3 and SC-001 cover the turn
  text and the request fields the route builds (first request, repairs, plan-feedback turn). The tool results of the tool-use
  arm are outside them, by name, and are audit rows 17c and 17e (proposed follow-up).
- Q: Which US4 plants fail with the fix removed? → A: Only plants where the default cut keeps 3 or more letters of the term:
  with id 7 the numbered cut is at 61 bytes (64 less " #7"), so the term starts at byte 56 ("Rosal" kept) or byte 58 ("Ros"
  kept); the byte-60 plant (1 letter kept) is dropped. A listed secret crosses the cut itself, not byte 64. The control-character
  plant names its id and cleaned length: id 7, 62 bytes after cleaning (`text::oneLine` turns the control character into a blank,
  so the length is kept), longer than 61, so it is cut, with the term at byte 54 ("Rosalin" kept).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The repair turn never names a track by its own name (Priority: P1)

A person runs a full song with an AI model and has not shared track names. A window's first draft is rejected and the
program asks the model to repair it. Whatever the song's tracks are called (two tracks with the same name, a track renamed
since the window was planned, a very short name, a name with odd characters), the repair text names the window's track by
the name the model was sent for it, or by a neutral place, never by the song's own name.

**Why this priority**: this is the leak itself: a withheld or private name leaves the machine.

**Independent Test**: on planted base snapshots, build every attempt of a window with the route's own request builders (first
request, repair after an unparsable draft, repair after a draft with issues, the plan-feedback turn) and send each through the
route's provider chain in three forms: names withheld (chain a), names shared (chain b) and no privacy layer (chain c); capture
the bytes the provider receives and run both checks of the Clarifications (J4717 revision). The plants are chosen so that each
fails with the fix removed (Clarifications, J4717 revision: planted names do not reach the composed route).

**Acceptance Scenarios**:

1. **Given** a song with two tracks both named "Velvet", **When** the repair turn for the second one is sent, **Then** in
   chains (b) and (c) the bytes contain no "Velvet" and the window line, the `track` field and the `task` field name the track
   as "track at position 1 (counted from 0)" and `track1@...`; in chain (a) no "Velvet" either (the alias layer replaces the
   first duplicate, so chain (a) alone would pass without the fix).
2. **Given** a window planned for track "Harbour" that is renamed "Quay" in the base snapshot and keeps its id, **When** the
   repair turn is sent, **Then** "Harbour" is in no chain's bytes, and the window's words are the sent name "Quay" (allowed in
   chains b and c, aliased in chain a).
2b. **Given** the same window when the base snapshot no longer has a track with the window's id (the renamed track is a new
   track), **When** the repair turn is sent, **Then** the words are "the window's track", the `task` is `track@...`, and neither
   "Harbour" nor "Quay" is in any chain's bytes.
3. **Given** a track named "Jo" (2 characters, never replaced by the privacy layer in text), **When** the repair turn is
   sent, **Then** "Jo" as a whole word is not in the outbound bytes; the line and the request's `track` and `task` fields name
   the track by its position (FR-002: a sent name under 3 characters is never used, because the privacy layer can't replace it).
   This covers the turn text and the request fields the route builds; the tool-use arm's tool results are outside it (audit
   rows 17c and 17e).
4. **Given** two tracks whose names hold the same line break and control character, **When** the repair turn for the second
   one is sent, **Then** in chains (b) and (c) the bytes hold neither the raw name nor its JSON-escaped form and no line break
   from the name, and the words are "track at position N (counted from 0)"; in chain (a) the same. (A unique such name already
   gets its cleaned sent name today, so only the duplicate discriminates.)
5. **Given** a song with exactly one track of that name, plain names of 3 or more characters and no private mark, **When**
   the repair turn is sent, **Then** the lines and the `track` field are unchanged from today (the sent name), apart from a personal word joined with `_` (FR-012), so existing golden
   lines for that case stay as they are; only the `task` field changes (`track<i>@...`).
6. **Given** a unique multi-word track "Song for Greta" and a window on it, **When** every attempt is sent with names withheld,
   **Then** neither `song_for_greta` nor `greta` is in the bytes in any form, and the `task` field is `track<i>@<from>-<to>`;
   **and When** names are shared with the personal term "Greta", **Then** no `greta` is in the bytes outside the replaced
   placeholder (the `task` field carries no name).

---

### User Story 2 - A private-marked track's name is never sent (Priority: P1)

A person marks a track private (MG-4303). No request about the song is sent; and if a later stage lets a route leave marked
parts out, the repair formatter still never writes the marked track's own name.

**Why this priority**: MG-4303 promises private marks on every route; the formatter must not depend on the route's refusal.

**Independent Test**: plant a song with a unique private-marked track named "Secret Choir"; run the real window route; expect
zero sends and no "Secret Choir" in any captured byte, record or log line bound for a model; call the formatter directly on
that song, with the window on that track and a draft entry that names "Secret Choir" by its own name, and expect no "Secret Choir"
in any line (a doubled name is not enough: a duplicate is already named by position without the private-part check).

**Acceptance Scenarios**:

1. **Given** a song with a private-marked track, **When** the full-song window route starts, **Then** it is refused before any
   send (as today, `full_song_workflow.cpp:624`) and the scripted provider counts zero requests. The refusal carries the
   private-marks code (`private.part`), so another refusal can't pass for this one.
2. **Given** the same song with the marked name unique, **When** `formatRepairIssueLines` is called with that track's window and
   a draft entry naming "Secret Choir", **Then** no line contains the track's own name, and the window place and the entry place
   name it by position or leave it out.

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

**Independent Test**: track names whose default sent name is cut, with the personal term "Rosalind" across the cut (id 7, so the
numbered cut is at 61 bytes: a 70-byte name with the term at byte 56, where the cut leaves "Rosal"; one with the term at byte
58, where it leaves "Ros"; and a name with a control character, 62 bytes after cleaning, which MG-3551 numbers and cuts too, with
the term at byte 54, where the cut leaves "Rosalin"); sharing on, personal terms {"Rosalind"}; capture the outbound bytes after
the privacy layer; none of "Ros", "Rosa", "Rosal", "Rosali", "Rosalin", "Rosalind" appears in them by either check of the
Clarifications (J4717 revision: whole words split at every character that is not a letter or digit, so `_rosal` counts, and a
substring search in the name-derived fields), in raw or JSON-escaped form, JSON keys included; a model answer naming the sent
form maps back to the track.

**Acceptance Scenarios**:

1. **Given** the planted name and policy, **When** any request naming that track is sent, **Then** the outbound bytes contain
   no prefix of 3 or more characters of the term at the cut.
2. **Given** a listed secret that crosses the cut (byte 64 less the ` #<id>` ending), **When** the request is sent, **Then** no part of the secret is in the bytes.
3. **Given** a name that isn't cut, or no personal terms, **When** a request is sent, **Then** the bytes are unchanged
   from today, apart from a personal word joined with `_` (FR-012).
4. **Given** names shared, the personal term "Greta" and a unique track named "Song_for_Greta", **When** any request naming it
   is sent, **Then** no `greta` is in the bytes by either check, and the term's placeholder stands in its place (FR-012).
5. **Given** a Windows user called "Max" (a personal word), **When** a request with the tools and tool results of any role is
   sent, **Then** every tool name, tool description and field name (`max_velocity`, `max`) is unchanged, and "Song_for_Max" and
   "Max" in names and running text are replaced (FR-012, ruling 505).

### User Story 5 - A run's records say which request a note came from (Priority: P1)

A person or research reads the records of a full-song run. Each accepted note names the request it came from, also now that the
request names its track by position.

**Why this priority**: a wrong origin in the records is worse than a missing one; a paid run cannot be repeated for it.

**Independent Test**: run the full-song command with the mocked provider and tool use, and compare the window named in the
checkpoint, the request log, the tool log and the note origins with the windows of the plan.

**Acceptance Scenarios**:

1. **Given** a mocked run with accepted notes, **When** its records are read, **Then** each accepted note names a request or tool
   answer of its own window, no request row falls to window 0, and every record names a window by the plan's key (FR-008).
2. **Given** a checkpoint written before this change, also one with a window that was not started yet, **When** the run is resumed,
   **Then** it is refused before anything is sent, and the checkpoint keeps its bytes (FR-008).

### Edge Cases

- The window's track name matches exactly one track, but that track's sent name is its alias "track #3": the alias is used.
- The window's track name matches nothing and the song has one track of that role: no guess; the neutral place is used.
- The person shares track names (`PrivacyPolicy::shareTrackNames`): the sent (cleaned, redacted) name of a unique match is
  used as today; a non-unique or missing match still uses the neutral place, never the raw name (Clarifications).
- The draft is not JSON (empty issue list): the single unparsable-draft line carries the same window place and follows the
  same rule (`result_ingestion.cpp:335`).
- A section label: the repair lines name sections by number only (`result_ingestion.cpp:298-301, 333`); no label is added.
- The window's position is unknown (track not in the snapshot at all): the place says "the window's track" without a number.
- A track named like a role ("Bass", "Piano"): the alias layer leaves role names as they are by design (they say nothing
  private, MG-179); the formatter uses its sent name when it is unique, as for any other name.
- A unique track whose sent name has under 3 characters ("Jo"): named by its position, because the privacy layer replaces
  names in text only from 3 characters on (FR-002); an entry line leaves such a name out too. In repair lines the entry line carries the window place; plan-feedback lines
  (`formatIssueLinesWithPositions`, through `checkWindowDraft`) carry no window place, and write no name either.
- A unique track that has a private part (MG-4303 mark on the track, or marks that can't be read): named by its position, and
  an entry line leaves its name out, so the formatter never writes it even when called directly (FR-005).
- A window whose track id is 0 means "unknown" and gives "the window's track". Songs built in tests and the canonical song of
  `repairIssueTextSha256` therefore give their tracks nonzero ids, and every window place carries its track's id; otherwise the
  common case (a unique plain name) would print "the window's track" and the canonical text would stop pinning it.
- A name of 59-64 bytes that is not plain is numbered and cut by MG-3551 like a name over 64 bytes; FR-011 covers it.
- Names shared, a listed personal term joined with `_` ("Song_for_Greta", term "Greta"): the term is replaced (FR-012).
- The personal word is also a program word (user name "Max", field `max_velocity`): the field name stays, the name is replaced
  (FR-012, ruling 505).
- The personal word is also a part of a word of MGL (user name "Max", MGL's `MAX_LEAP`; user name "Dorian", MGL's `KEY D_DORIAN`): in a
  text that carries MGL or its grammar the word of MGL stays, the name of a scale only where the grammar takes one; "Max" in a lyric, a title or a file name is replaced (FR-012).
- Names shared and a track called exactly like the user ("max"), used as a JSON key: the key is replaced (FR-012).
- A run stopped by an older version, with a window that was not started: refused, nothing is sent (FR-008).
- Two windows with the same track position and bars can't be told apart by the sent task: no window is chosen (FR-008).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repair-turn lines MUST name the window's track only by the sent name of exactly one matching track of the
  base snapshot. With 0 or 2+ matches they MUST NOT contain the window's raw name.
- **FR-002**: The window place MUST identify the window's track by its stable id. If that id is in the base snapshot, its
  name matches exactly one track, its sent name has at least 3 characters and the track has no private part (MG-4303; marks
  that can't be read count as private), the line uses its sent name; otherwise, if the id is in the snapshot, the line names it
  by its position in the base snapshot, counted from 0 ("track at position 3 (counted from 0)"); if the id is not in the
  snapshot (or is 0), the line says "the window's track". No other track's name and never the name string of the window is used
  in its place, in any fallback.
- **FR-003**: No text built by the full-song window route for a model MUST contain a track name that is not a sent name
  of the base snapshot, nor any form derived from a name other than the sent name of FR-002. This covers the window request's `track` field
  (`full_song_workflow.cpp:217`), which MUST carry the words of FR-002 for the window's track, and the `task` field
  (`full_song_workflow.cpp:216`), which MUST be `track<i>@<from>-<to>` (i = the position of the window's track in the base
  snapshot, counted from 0) or `track@<from>-<to>` when that track is not in the base snapshot, and is never built from a name
  (`keyName`, `:98-104`, lowercases a name and joins its words with `_`, which the privacy layer never matches). The `issues`
  field holds issue codes only, never a name. The lines of the plan-feedback turn (`planFeedbackTurn`, `:36-43`, sent at `:783`)
  come from `checkWindowDraft`, whose entry places follow FR-005. The plan's window key is unchanged and never sent; the
  request keys of the run records and checkpoints follow FR-008.
- **FR-004**: The rule MUST hold whether or not a privacy layer sits between the route and the provider, and whether or not
  the person shares track names: the formatter and the request builders are safe on their own. The window tool results
  (`critiqueClientTools`, `windowToolSet`, `extraWindowTools`, `full_song_workflow.cpp:786-790`) carry sent names and are
  protected by the privacy layer only; they are an audit row (FR-006) with its own decision, not covered by this sentence.
- **FR-005**: A song with any private mark MUST still be refused before any send on this route (MG-4303 stage 1, unchanged),
  and the formatter MUST NOT write the name of a track with a private part in any line (window place or entry place), also
  when called directly and also when that name is unique.
- **FR-006**: The audit MUST list every place in the product source where a track or section name is written into text,
  JSON or tool results bound for a model, at least: `result_ingestion.cpp:332-334, 451, 544, 553, 647, 682-711`;
  `full_song_workflow.cpp:217`, `:216` (task), `:783` (`planFeedbackTurn`), `:726` (`draftValidator` lines, a caller's seam),
  `:786-790` (window tool results); `chart_repair.cpp:92, 211` (lane list: the raw `t.name`, not cleaned as MG-3551 requires, so
  a line break adds lines); `concurrent_realisation.cpp:191`; the consent preview of a request; the `track` fields of
  `context_compression.cpp:399`, `critique_iteration.cpp:595`, `critique_check_guard.cpp:133`, `durable_critique.cpp:40, 310`,
  and every other request builder found by a text search of `src/` for writes of a track's `name` or a section's `label`
  (and of `SentTrackNames`, `songForProvider`, `nameForProvider`) followed to the request they reach. Each row MUST carry
  exactly one decision from this closed list, with its reason: (a) fixed here, with its test; (b) safe, for one of these
  reasons only: unique sent name; replaced by a privacy layer that is on that route; not model-bound; the name is the model's
  own words; the person's own chart text that is the request's content on a route that refuses marked songs; or a
  caller-supplied test or experiment seam that no product route sets; (c) handed to
  a named ledger id; (d) proposed follow-up for the lead to allocate (one new id for the group), for a row on another route that
  can send a raw name without a privacy layer in front (see Clarifications). A site with two paths is split into one row per
  path; no row carries two decisions.
- **FR-007**: Each "fixed here" row MUST have a planted test that captures the outbound bytes after the privacy layer and
  finds no raw name, and whose plant fails with the fix removed. "No raw name" is checked by both checks of the Clarifications
  (J4717 revision): case-insensitive whole words split at every character that is not a letter or a digit (`_` included), and a
  substring search in name-derived fields, in raw and JSON-escaped form, over every captured request of every attempt (first
  request, repair after an unparsable draft, repair after a draft with issues, plan-feedback turn); and the `task` field matches
  `^track[0-9]*@[0-9]+-[0-9]+$`.
- **FR-008**: The change of the repair-turn text MUST be versioned: `repairIssueTextSha256` gets its new value, the experiment
  record field `repair_turn_text_sha256` carries it, records that cite the old value keep it (not rewritten), and runs with
  different values are separate arms that are never pooled in one analysis. Research MUST be told the old and new values
  (through the lead) before the change joins the integration branch. Because the `task` field changes in every window request
  (FR-003), the same holds for every request text of the route and the hashes taken over it: the GEN census request bytes
  (`tests/tools/real_validation.cpp:4485-4487`, `census_sha256`) and the first-request bytes of each window
  (`fullsongFirstRequest`, `:5183`) change too. Research is told the old and new values of all three, and runs made before
  and after this change are never pooled (J4717c R2). `census_sha256` also covers the hash of the program that wrote it, so it
  differs from build to build; two censuses are compared by their `request_bytes`, not by that one value.
  The records, the tool log, the receipts, the checkpoint and the test mocks turn the sent task back into the window in one
  shared place (`windowSentTask` of each window), and every record names a window by one form only: the plan's window key
  (`window`, `key`). A sent task that belongs to no window, or to more than one, is not turned into any window.
  The checkpoint's settings line holds the version of the window request text (`window_request_text_sha256`, the hash of the
  requests of a small fixed song). A checkpoint without it, or with another one, is refused before anything is sent
  (`real.checkpoint_settings_mismatch`), so no run holds requests of two texts, also when some of its windows were not started
  yet. The keys keep their form as a second guard: should a request differ all the same, a saved answer to the other request is
  refused (`real.replay_diverged`) and an open request stays "uncertain". Neither is sent a second time.
- **FR-009**: The neutral-place words of FR-002 are text a model reads, not text the person sees; any new person-visible text
  added by this feature MUST be marked owner wording in the plan and the tests.
- **FR-011**: When names are shared, a sent track name that is cut (its default sent name is the numbered form of MG-3551 and
  the cleaned name is longer than 64 bytes less the ` #<id>` ending, `sent_names.cpp:26-30`, so a 59-64-byte name that is not
  plain is covered too) MUST be cut
  only after the person's own policy (listed secrets, personal terms) has been applied to the whole name, so a secret or a
  personal term that the policy replaces in the whole name is replaced before the cut and no fragment of it (no whole word that
  is a prefix of 3 or more characters) is sent. The cut itself stays the cut of today (between letters, keeping the `#<id>`
  ending of MG-3551); the cut can then split only a placeholder or a word the person's policy does not protect. If the safe form
  equals another track's sent or safe form, it gets the next ` #<n>` ending as MG-3551 does, never the default form. An answer
  that names the track by this sent form MUST lead back to the same track. Names that are not cut, and names in which the
  person's policy replaces nothing, send the same bytes as today, apart from a personal word joined with `_` (FR-012). (Reviewer note, 2026-12-25, reversible: the earlier
  "word-boundary cut" was dropped because it changed the bytes of every long name without listed terms, against SC-003 and the
  last sentence here, and gave no protection beyond policy-first redaction.) The same order fault in the 200-byte cut of other
  names in `songForProvider` (title, section label and type, engine, group, motif id; `src/ai/consent/sent_names.cpp:78-102`) is listed in the
  audit as a proposed follow-up, not fixed here. The consent preview MUST show the bytes that are sent (the safe form), because it
  is built through the same privacy layer with the request's song tracks; a preview built without them is fixed here or listed
  in the audit.
- **FR-012**: The person's personal-term pass MUST treat `_` as a word boundary (like every character that is not a letter or
  a digit), so a listed term joined to other words with `_` is replaced, in any request text, the shared track names included.
  The alias pass of MG-179/611 is unchanged. Text with no listed term next to a `_` sends the same bytes as today, except where
  the next sentences keep a word that is replaced today.
  A personal word is replaced in names and in running text; the keys of a JSON object, tool names and tool descriptions written
  by MidiGenesis are never changed (ruling 505, 2026-12-28: the Windows user name is a personal word, so for a user called
  "Max" the field `max_velocity` would become a field that does not exist). In running text and tool results a personal word is
  left as it is only in three cases: the whole word around it begins with a small letter and is (a) the key of a JSON object (`"max":`,
  also in JSON inside a JSON text), or (b) made of small letters, digits and `_` only, with at least one `_`, not ending in
  `_`, and longer than the personal word itself (`max_velocity`; a user name `max_power` is replaced); or it is (c) one of MGL's own words
  with a `_`, longer than the personal word and written exactly like it, in a text that carries MGL or its grammar (the word `MGL`
  stands in it, as in `MGL 1`, `mgl_grammar` or `mgl.compile.max_leap`). These words are a closed list taken from the grammar
  (`MAX_LEAP`, `DRUM_MAP`, `KEY_CHANGE`, `RETROGRADE_INVERSION`). The name of a scale stays only where the grammar takes one, also when
  it is the personal word itself: `KEY D_DORIAN`, `MODULATE D_DORIAN`, `SCALE DORIAN`; these places are read from the grammar too. Shared track names are names, never program words: a shared
  track name that holds a personal word always gets a safe form, also where the text pass alone would leave the word because the
  name looks like (a) (a track called "max", used as a JSON key), (b) ("song_for_max") or (c) (a track called "MAX_LEAP"), and an answer that uses the safe form of
  such a name leads back to its track. Listed secrets, paths and e-mail addresses are
  still removed everywhere, tool descriptions included. Known limit: a person's own joined word all in small letters
  ("song_for_max") in free text, a title or a section label can't be told from a program word and stays. The other way round, in a
  request of a song that shares a track called exactly like the user in small letters, the program's own JSON key of that name
  (`"max":`) can't be told from the track either and is replaced; the answer gets the name back.
- **FR-010**: The core stays Qt-free; no network, no new provider path, no change to what is sent beyond FR-001 to FR-003, FR-011 and FR-012.

### Key Entities

- **Window place**: the section number, the window's track (sent name or neutral place) and the bar range of one window.
- **Sent name**: the cleaned name a request builder writes for a track (MG-3551). After the privacy layer it
  becomes its `<role> <n>` alias (names withheld) or, for a cut name or a name that holds a personal word, its safe form
  (names shared, FR-011, FR-012).
- **Model-bound text**: everything a request carries to a provider: the system text, turn text, tool results,
  earlier tool-call inputs and tool descriptions, judged before the privacy layer.
- **Audit row**: file:line, what name is written, where it goes, decision, test or handed-to id.

## Success Criteria *(mandatory)*

- **SC-001**: Over the turn text and the request fields the route builds (the tool-use arm's tool results are outside, rows
  17c and 17e), for each planted song (duplicate name, renamed track with the id kept and with the id gone, 2-character name,
  duplicate control-character name, unique multi-word name "Song for Greta" withheld and shared with the term "Greta", unique
  private-marked track), 0 occurrences of a planted raw name by both checks in the captured outbound bytes, in every chain where
  the scenario forbids it; each plant fails with the fix removed.
- **SC-002**: The private-marked song gives 0 requests to the provider.
- **SC-003**: For a song with unique plain names of 3 or more characters and no private mark, the repair lines and the
  window request's `track` field, as the route builds them before the privacy layer, are byte-identical to today's; the `task` field is `track<i>@<from>-<to>` for every window.
- **SC-005**: With the planted cut names (id 7, cut at 61 bytes: 70 bytes with the term at byte 56 and at
  byte 58; 62 bytes after cleaning with a control character and the term at byte 54), and with "Song_for_Greta" shared (FR-012),
  0 fragments (prefixes of 3+ characters of the term, by both checks, `_` splitting words) in the outbound bytes; the same for a listed secret across the cut; 1 of 1 model answers naming each sent form maps back to its
  track; the consent preview bytes equal the sent bytes.
- **SC-004**: 100% of the audit rows have a decision and a file:line; 0 rows "to be decided".
- **SC-006**: In a mocked full-song run with tool use, 100% of the accepted notes name a request or tool answer of their own
  window, and 0 request or receipt rows stand under window 0 by default (FR-008). A checkpoint without the version of the request
  text, or with another one, gives 0 requests, with one of its windows not started.
- **SC-007**: With the user names "Max", "Mark", "Grace" and "Lane", 0 tool names, tool descriptions and field names of any
  role's tools and tool results change; with "Max", 0 of the planted names ("Song_for_Max" in text and tool results, the shared
  tracks "song_for_max" and "max", the second as a JSON key; "Max" in a lyric, a title and a file name) keep the word, and MGL's `MAX_LEAP` is unchanged in the
  instructions, in a plan, in a tool answer and in the answer of `mgl_grammar` (FR-012).

## Assumptions

- User-path test: no product command sends the full-song window route to a model (the command line and MCP use its offline form).
  The `fullsong` command with the mocked provider, run in CTest, stands for the user's path. A pass of this feature speaks for the
  full-song window route; the AI verbs still send real names (research.md R5, owned by MG-4315, MG-4324 and MG-4596).

- Decision 201 (plan approval): the changed `task` field and the safe forms change request bytes, so a send recorded under a plan
  approval made before this change is refused (its bytes differ from the approved cell). That is the intended safe direction;
  a new approval is needed. The `task` field never reaches a factory cell; only FR-012 can change the bytes of one.

- The neutral place uses the track's position in the base snapshot, because the model already sees tracks in that order in
  the score context; it reveals no name.
- Model-bound text written from the model's own earlier words (finding and claim tracks, `result_ingestion.cpp:682-711`) is not
  a new disclosure and is classified safe, provided the program does not swap in the song's name before resending.
- Overlaps: MG-4303 (private marks, routes) owns the route refusal; MG-3551 owns sent names; MG-179/MG-611 own the alias layer;
  MG-3817 owns the repair-turn location (its text changes here as a later change, its spec folder is not edited). This feature
  uses them and changes none of their contracts.
