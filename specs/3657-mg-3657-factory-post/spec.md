# Feature Specification: Song factory post-step (MG-3657)

**Feature Branch**: `feat/mg-3657-factory-post`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3657 Song factory post-step. Owner decision 195: 'make create fully implement the song
factory'. Each reply is checked, written as MG Chart and exported to MIDI with all lanes; the judge's number checks run as
metrics and guards with named codes; accept and the MG-3647 coverage receipt run per song; likeness fingerprints are
compared against the existing catalogue; each song ends delivered or held with a named reason; the first attempt is kept
apart from any repair; every post-reply change is an explicit append-only event with author, reason, before and after
hashes and time; tests on dev fixtures with planted failures for each guard." Sources (read only): the engineering
factory proposal (MidiGenesis-tmp steer-dialogue eng-song-factory-proposal.md, §3.0a and §3.7), Music's factory
provenance, research's how-it-works note, the PM provenance record, and the old judge, likeness and build scripts of the
funk and industrial factories.

## Background

The 400 factory songs (200 funk, 200 industrial) were built after the model call by ad-hoc Python: a 598-line builder
turned the chart into MIDI, a Python judge measured it and a Python likeness check compared riffs and hooks. No MidiGenesis
program was used after the call. Hand steps left no record: industrial song 102 was changed by hand with no note, a
"fix bends" script rebuilt 92 MIDI files silently, and a likeness exemption lived in a side table. This feature makes the
post-step part of the product: only product code checks the chart, builds the MIDI, measures it and decides, and every
change after the reply is an event in the song's own log.

## Clarifications

### Session 2026-12-17

- Q: Own event log or the MG-3659 record? → A: The MG-3659 record API only (lead, 2026-12-17): the post-step's own
  `events.jsonl` interface and the `factory event` / `factory check` commands are withdrawn; `factory record event|check`
  and `factory state` replace them.

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: How does the post-step know which song folder and number to use? → A: `--song DIR` names the song folder; the song
  number is `--number NNN`, else the folder's name. The folder is created when missing.
- Q: What happens when two post-steps write the same song at once? → A: The attempt folder is created exclusively; the
  loser is refused with `factory.attempt_exists` (exit 3) and writes nothing; it is never merged or renumbered silently.
- Q: Which clock is "EST" in an event? → A: A fixed UTC-5 offset (the owner's times are EST), written beside UTC; the
  checker never reads the times.
- Q: Does a catalogue entry with the song's own number count as a match? → A: No. Entries with the same number are
  skipped, as the old judge skipped the song itself.
- Q: Does an override clear a guard for later attempts too? → A: No. An override names its attempt and rule; a new
  attempt is judged afresh and needs its own override.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Turn one reply into a checked song or a held song with reasons (Priority: P1)

A person (or the batch runner) has one model reply for song NNN. They run the post-step on it. The product checks the
chart, builds the MIDI with every named lane of the dialect, measures it, and ends with the state `ready` (deliverable) or
`held` with every reason named by code. Nothing is sent to any model.

**Why this priority**: This is the core of the post-step; delivery (MG-3658) and every later step read its result.

**Independent Test**: Run the post-step on the funk dev fixture chart: the attempt folder holds the reply, the chart, the
MIDI and the post record; the MIDI bytes equal `midi-export --dialect funk` of the same chart; the record lists every
check with its verdict.

**Acceptance Scenarios**:

1. **Given** a valid funk chart reply, **When** the post-step runs, **Then** attempt-1 holds `reply.txt`, `chart.mgchart`,
   `song.mid` (27 named tracks in dialect order, empty lanes included) and `post.json`, and the MIDI equals the bytes of
   `midigenesis midi-export FILE --dialect funk` byte for byte.
2. **Given** a reply whose chart has an unreadable line, **When** the post-step runs, **Then** the song is `held` with
   `factory.check.error` naming the first error's code and line, and no MIDI is reported as kept.
3. **Given** a reply with no chart at all (no SONG or PAT line), **When** the post-step runs, **Then** the attempt is held
   with `factory.reply.no_chart` and nothing is built.
4. **Given** an industrial chart, **When** the post-step runs, **Then** the MIDI has the 26 industrial named tracks and
   the industrial thresholds are used.

---

### User Story 2 - The judge's number checks as named product guards (Priority: P1)

Each numeric check of the old judge runs as a product metric with a versioned rule id and a guard with a named code and a
named threshold per profile (funk, industrial). A failing hold guard holds the song; a remark guard is listed but does not
hold; the read-back metrics report `pass`, `inspect` or `not_measured` and never hold (except a stuck note longer than 8
bars).

**Why this priority**: Without the guards the post-step cannot tell a broken song from a good one, and the old judge was
outside the product.

**Independent Test**: Run the judge unit test: for every guard, a planted failing song gives that guard's code and a
planted passing song does not.

**Acceptance Scenarios**:

1. **Given** a song whose snare, hat, bass or rhythm-guitar loudness is flat (P90-P10 under 10 over at least 16 notes),
   **When** judged with the funk profile, **Then** it is held with `factory.judge.flat_loudness` naming the lane.
2. **Given** a song 60 seconds long, **When** judged, **Then** it is held with `factory.judge.length`.
3. **Given** a song with fewer ghost-to-backbeat gap than 32, **When** judged, **Then** the read-back metric
   `readback.ghost_gap` reads `inspect` and the song is not held for it.
4. Each guard listed in FR-006 has one planted fail and one planted pass case.

---

### User Story 3 - Likeness against the catalogue (Priority: P2)

Each song gets a riff and hook fingerprint. The post-step compares it with a catalogue (an old fingerprints file, or the
fingerprints of delivered song folders). A song at or over the threshold is held and the nearest match is named.

**Why this priority**: Near-duplicates of existing songs must not be delivered as new songs.

**Independent Test**: Post the dev chart with a catalogue that holds the dev chart's own fingerprint under another
number: the song is held with `factory.likeness.riff` or `factory.likeness.hook` naming that number.

**Acceptance Scenarios**:

1. **Given** a catalogue holding a fingerprint equal to this song's, **When** posted, **Then** held with the likeness code,
   the matched number and the value.
2. **Given** an empty catalogue, **When** posted, **Then** likeness reads `pass` with 0 songs compared.
3. **Given** a held likeness and an `override` event that names `factory.likeness.riff` with an author and reason, **When**
   the song's state is read, **Then** it is `ready` with the override listed as an override, never as a pass.

---

### User Story 4 - Accept and coverage per song (Priority: P2)

A song made from a parent (a morph or edit follow-up) needs the independent acceptance (MG-3628) bound to the exact chart
and MIDI of this attempt (an `mg.binding/1` record, MG-3652) and its MG-3647 coverage receipt. A scratch song records both
as `not_applicable`, never as a pass.

**Independent Test**: Post a scratch song: accept and coverage read `not_applicable`. Post with a parent and no binding:
held `factory.accept.missing`. Post with a binding whose MIDI hash differs: held `factory.accept.mismatch`. Post with a
matching binding whose verdict is not a strict pass: held `factory.accept.not_strict`. A matching strict pass with its
receipt: accept `strict_pass` and the receipt's hash and summary recorded.

---

### User Story 5 - First attempt kept apart, every change an event (Priority: P1)

Attempt 1 (the raw reply) is never edited. A join, repair, hand edit or rebuild is a new numbered attempt with its kind and
parent attempt. Every change after the reply (post, join, repair, hand, rebuild, override, render, deliver) is one line in
the song's append-only event log with kind, author, reason, before and after sha256 of each file it touches, and the time
in UTC and EST, each line chained to the previous one by hash. A checker refuses a song whose files differ from the hashes
of the last event that touched them.

**Why this priority**: The lessons of song 102 and the 92 silent rebuilds; scores must never mix first-pass and repaired
results.

**Independent Test**: Post attempt 1, post a repaired reply as attempt 2 (kind repair, parent 1): both attempt folders stay
readable with linked hashes; edit attempt 1's chart by hand: `factory state` (and `factory record check`) refuse with
`factory.record_mismatch` naming the file; the change recorded with `factory record event --kind hand_edit` passes the check.

**Acceptance Scenarios**:

1. **Given** an existing attempt-1, **When** the post-step runs again on the same song, **Then** it writes attempt-2 and
   leaves attempt-1's bytes unchanged.
2. **Given** a hand edit of a song file with no event, **When** `factory state` runs, **Then** exit 5 with
   `factory.record_mismatch` naming the file and both hashes (MG-3659 checkRecord).
3. **Given** an event log line changed after it was written, **When** checked, **Then** `factory.record_chain`.
4. **Given** an override event without a rule, **When** recorded with `factory record event`, **Then** refused
   (`factory.record_schema`) and nothing appended.

### Edge Cases

- A reply that is empty or holds only prose: `factory.reply.no_chart`, attempt kept, nothing built.
- A reply wrapped in `BEGIN CHART` / `END CHART` lines with prose around it: only the lines between are the chart; the
  reply bytes are kept unchanged beside it.
- A chart that builds no notes at all: held `factory.build.nothing_written`.
- A song folder whose event log is missing while attempt folders exist: the checker refuses (`factory.record_mismatch`).
- A catalogue file that cannot be read: refused before anything is written (`factory.io`), never treated as empty.
- A song with too few notes for a read-back metric: that metric is `not_measured`, never `pass`.
- The song folder path given under the holdout folder: refused by the product's holdout guard.
- Two post-steps on one song at once: the second is refused `factory.attempt_exists` and writes nothing.
- An override names one attempt; a later attempt is judged afresh.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** The post-step MUST read one reply file and a dialect (funk or industrial), take the chart text (the whole
  reply, or the lines between `BEGIN CHART` and `END CHART` when both are present), and run the product chart check
  (MG-3593). Any check error holds the attempt with `factory.check.error` naming the first error's code and line.
- **FR-002** The post-step MUST build the MIDI with the product chart expansion and writer (MG-3571, timing rules of the
  chart's version), giving the same bytes as `midigenesis midi-export FILE --dialect D`, with every named lane of the
  dialect in dialect order (27 funk, 26 industrial), empty lanes kept.
- **FR-003** Each run of the post-step MUST write a new attempt folder `attempt-N` (N one higher than the highest existing)
  under the song folder, never overwriting a file; attempt 1 is the first attempt; later attempts carry a kind (`join`,
  `repair`, `hand`, `rebuild`) and their parent attempt number. A first attempt when attempt folders exist, or a later
  kind without an existing parent, is refused (`factory.usage`).
- **FR-004** Each attempt MUST hold `reply.txt` (the input bytes unchanged), `chart.mgchart` (the chart text checked),
  `song.mid` when built, and `post.json` (`mg.factory.post/1`): song number, title, dialect, attempt number, kind, parent,
  the sha256 of each file, the chart check summary, the timing rules, every judge metric and guard, likeness, accept,
  coverage, the state (`ready` or `held`) and the hold reasons as codes with messages.
- **FR-005** (amended 2026-12-17, lead: use the MG-3659 record API) The song folder MUST be an MG-3659 record
  (`record.json` written by `factory record init` before the first post; the post-step refuses a folder without one with
  `factory.record_missing`, a record that does not check clean with its MG-3659 code, and a record with an open send).
  Every change after the reply MUST be an MG-3659 event (`mg.factory.event/1`) appended through that record API, never a
  second log: per attempt the post-step appends a `step` event `chart` (or the `join`, `repair`, `hand_edit` or `rebuild`
  event the attempt kind names) with `reply.txt` and `chart.mgchart`, a `step` event `midi` with `song.mid` (input the
  chart sha256, output the MIDI sha256) when built, a `step` event `scores` with `post.json`, `fingerprint.json` and the
  other attempt files, and when held a `state` event `held` with the reason codes. Each event's data names the attempt,
  its kind, the parent and any owner order. The author is `tool:midigenesis@VERSION` unless `--author` names the person
  (`person:NAME`), tool or agent (`agent:SESSION`). Changes outside the post-step (an override with data.rule and
  data.attempt, a hand edit, a rerender) are recorded with `factory record event`.
- **FR-006** The judge MUST run these guards with named codes and per-profile thresholds (funk; industrial), each also
  reported as a metric with its value: `factory.judge.no_end` (no END OF SONG, hold), `factory.judge.track_layout`
  (names or order differ from the dialect, hold), `factory.judge.few_lanes` (lanes with notes under 3; 18, hold),
  `factory.judge.length` (outside 90-300 s; 90-270 s, hold), `factory.judge.silence` (a gap over 2 s, hold unless 4 s or
  less and the chart's comments name a stop, silence, gap, hole, rest or break, then a remark), `factory.judge.copied_bars`
  (share of bars repeating an earlier bar: hold over 0.60, remark over 0.35; hold over 0.35, remark over 0.15),
  `factory.judge.equal_chorus` (longest run of chorus bars with the same bass, rhythm-guitar and kick rhythm: hold over 16,
  remark over 8; hold over 8, remark over 4), `factory.judge.clashes` (half steps held half a bar or more between pitched
  parts: remark over 40; hold over 40, remark over 8), `factory.judge.machine_off` (industrial only: sequencer or
  arpeggio off the chord in more than 12% of half bars hold, more than 3 remark), `factory.judge.own_parts` (industrial
  only: fewer than 12 own parts besides the drum kit, or 18 lanes reached mainly by more than 4 doubles, hold),
  `factory.judge.flat_loudness` (funk: SNARE, HATS, BASS, GTL, GTR hold and KICK remark when P90-P10 is under 10 over at
  least 16 notes), `factory.judge.range` (funk playable ranges per lane: hold when more than 8 notes and more than 10% of
  the lane are outside, else a remark), `factory.judge.stuck_note` (a non-pad, non-drum note longer than 8 bars, hold),
  `factory.judge.three_hands` (more than 4 moments where SNARE, HATS, CYM and TOMS hits need three hands, remark).
- **FR-007** The read-back metrics MUST report `pass`, `inspect` or `not_measured` with their numbers and never hold:
  `readback.ghost_gap` (median firm backbeat minus median ghost at least 32, needs 8 of each), `readback.hat_spread`
  (P90-P10 at least 18 over 16 hits), `readback.chop_lengths` (75% of short GTL/GTR/CLAV notes 0.25-0.65 sixteenths, 16
  notes), `readback.horn_stabs` (75% of short horn notes 0.5-1.5 sixteenths, 8 notes), `readback.swing` (median offbeat
  sixteenth within 3 points of the header swing and 80% within 5, 8 offbeats), `readback.kick_bass_lock` (90% of written
  kick/bass unisons within 15 ms, 8 pairs), `readback.stuck_notes` (no non-pad note over 4 bars), `readback.keyswitches`
  (no note an octave or more under its lane's range). Industrial runs the same metrics; lanes it does not have read
  `not_measured`.
- **FR-008** Each song MUST get a fingerprint (the three most common two-bar riffs of the bass lane, else synth bass, as
  step and pitch-step pairs; the hook as pitch and time steps of the first lead lane with at least 6 onsets in the first
  chorus) in the old fingerprints shape. Likeness MUST compare it with every catalogue song: riff likeness at or over
  0.85 holds with `factory.likeness.riff`, a hook run of 8 or more equal steps holds with `factory.likeness.hook`; the
  reason names the nearest number and the value.
- **FR-009** Accept and coverage: without a parent the record MUST say `accept: not_applicable` and `coverage:
  not_applicable`. With `--parent` the post-step MUST read an `mg.binding/1` record: missing holds
  `factory.accept.missing`; a chart or MIDI sha256 different from this attempt's holds `factory.accept.mismatch`; a verdict
  other than strict pass holds `factory.accept.not_strict`. A coverage receipt given with `--coverage` is recorded by sha256
  and summary line, evidence only (MG-3647: it never changes a verdict); with a parent and no receipt, coverage reads
  `missing` (recorded, not a hold).
- **FR-010** A song's state MUST be derived from its newest attempt's `post.json` and the record's later `override`
  events for that attempt: `held` with the remaining reasons, or `ready`; an override clears only the rule it names and
  is listed under `overrides`. `delivered` is set only by MG-3658's `state` event `delivered` for that attempt.
- **FR-011** `factory state SONG_DIR` MUST report the MG-3659 record check (chain, a file differing from its last
  recorded hash `factory.record_mismatch`, a file no event names `factory.record_unrecorded`, a changed or broken line
  `factory.record_chain`) and the state: exit 5 for a record problem or a held song, exit 0 for ready or delivered.
- **FR-012** The post-step MUST make no model call, open no network connection, start no other program, and the judge,
  likeness, events and checker MUST live in the Qt-free core. Exit codes: 0 ready, 5 held, 2 usage, 3 input or output
  failure.

- **FR-013** (Music F-1; safety review A3) Scope split: every heavy check of the post-step (chart check, MIDI build,
  judge guards and read-back, fingerprints, likeness, events, checker) is C++ product code. Python stays only where it
  already is the independent tool: `accept.py` (MG-3628, with Music's silent-key, RG7, HD1, E1, legato, low-end and bass
  rules) and `coverage.py` (MG-3647). The post-step never starts them; it reads their outputs (the `mg.binding/1` record of
  MG-3652 and the coverage receipt) and checks that they name this attempt's bytes. No other Python is used.
- **FR-014** (Music F-2, F-8; safety review AC-5) Every output names the sha256 of the input it consumed: `post.json`
  records `inputs` (reply, chart, and each catalogue file, binding, coverage receipt and parent chart given, plus any
  `--pin NAME=FILE` the caller adds, such as the prompt sheet or brief), and `outputs` (MIDI, fingerprint). The judge,
  likeness, accept and coverage results name the MIDI sha256 they were measured on, which is the delivered MIDI's.
  `factory state` and the next post refuse a song whose record does not match (`factory.record_mismatch`). The judge rule version and the
  sha256 of its constants (thresholds and likeness constants) are recorded, so a change is a new rule version.
- **FR-015** (Music F-6) A `repair` or `hand` attempt (an edit to model text) needs `--owner-order REF` (a decision number
  or a verbatim quote with its time) besides author and reason; without it the attempt is recorded but held with
  `factory.repair.no_owner_order`, which no override clears. A `rebuild` event names the old and new versions
  (`--from-version`, `--to-version`). A `join` attempt records its seam rule in its reason. Only a verbatim `first`
  attempt is first-pass; join, repair, hand and rebuild attempts are never reported as first-pass (`first_pass` false).
- **FR-016** (Music F-7) The post record says `credit: none`; credit is set only by the binding record (MG-3652) after
  accept.py.
- **FR-017** (safety review item 12) Every path the post-step reads or writes (reply, song folder, catalogue, binding,
  receipt, parent, pins) passes the product holdout guard (`factory.holdout_path`, exit 3), so no holdout material
  enters a catalogue or a song.
- **FR-018** (owner decision 200, parity row 121) An override of `factory.likeness.riff` (a likeness exemption, decided per
  pair) clears the hold only when the recorded riff likeness is at most 0.90; above that the song stays held. The likeness
  reason records the value and the matched number, and the override is listed as an override, never as a pass.

### Key Entities

- **Song folder**: one song number's folder (`--song DIR`, number from `--number` or the folder name): the MG-3659
  record (`record.json`, `events.jsonl`) and `attempt-N` folders.
- **Attempt**: one reply with its kind, parent, files and post record.
- **Post record** (`mg.factory.post/1`): what the post-step measured and decided for one attempt.
- **Event** (`mg.factory.event/1`, MG-3659): one change after the reply, hash-chained, appended through the record API.
- **Fingerprint / catalogue**: riffs and hook per song number.
- **Binding** (`mg.binding/1`, MG-3652): the accept verdict bound to chart and MIDI hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** The dev funk chart posted through the factory gives MIDI equal byte for byte to `midi-export --dialect funk`.
- **SC-002** 100% of the guards in FR-006 and read-back metrics in FR-007 have a planted fail and a planted pass case that
  give the expected code or verdict.
- **SC-003** A planted hand edit of any song file with no event is refused by the checker in 100% of tested cases.
- **SC-004** A planted near-duplicate is held and names its match; a scratch song never shows accept as a pass.
- **SC-005** Re-posting a song never changes a byte of an earlier attempt.
- **SC-006** A repair attempt without an owner-order reference is held in 100% of tested cases; a song whose recorded
  input or output hash differs from the file is refused by the checker.

## Assumptions

- The per-song record `mg.factory.song/1` with its event chain (MG-3659, origin/feat/mg-3653-factory-core 224da5cfd) is
  merged into this branch ahead of P8; the post-step writes only through its API (lead message 2026-12-17).
- The old builder's list of written stops is not part of the product reader; a deliberate stop is read from the chart's
  comment lines (divergence from judge.py noted in research.md).
- The judge measures the product's own score of the chart (the same notes the exporter writes), not a re-read MIDI file.
- Industrial playable ranges were not part of the industrial judge; only funk has the range guard.
- Delivery folders, the index and the preview render are MG-3658; the binding writer in accept.py is MG-3652.
