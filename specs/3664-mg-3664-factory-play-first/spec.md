# Feature Specification: Listen-first picks (MG-3664)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3664-mg-3664-factory-play-first`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3664 AC-1..AC-3 (owner decision 200, parity rows 146 and 148, G-5): after a batch, songs go to a
"0 Play first" folder and playlist as the harness did, with the rule and its inputs recorded; metrics are labelled as
guards, never as quality claims; tests on dev fixtures.

## Background

The harness copied the delivered songs that differ most into "0 Play first" with a READ ME, so a person could start
listening with a varied set. It never ranked by quality: it started from the first delivered song and always took the
song farthest from all chosen ones in tempo, family, metre and tuning. Earlier picks moved to "earlier picks"; nothing was
deleted. It was remade at 20, 40, 80, 120, 160 and 200 delivered songs.

## Clarifications

### Session 2026-12-17

- Q: Which delivered version counts for a song? → A: the highest version in its folder (delivery - version N.json, else
  delivery.json), with that version's MIDI and post record.
- Q: Which "Listen at" times are given? → A: the times of the barest place and the highest-note place from that version's
  notes; when absent, the first "Listen for" time.
- Q: Is the READ ME replaced in place? → A: no; the previous one moves to "earlier picks" first (FR-004), then the new one
  is written.
- Q: Does the pick need a renderer or WAV? → A: no; the harness required a WAV, the product picks from MIDI and copies a
  WAV only when one lies beside the MIDI.
- Q: What does "delivered count" count? → A: album folders holding a factory delivery record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A varied first set to play (Priority: P1)

After a batch, a person runs the pick over the album and gets "0 Play first" holding copies of the chosen songs' MIDI
files, a READ ME that says they were picked because they differ (nobody listened, no quality judgement), a playlist when
asked, and a record of the rule and every input.

**Why this priority**: Parity row 146; it is how the person starts listening.

**Independent Test**: A planted album of delivered songs with known tempos, families, metres and tunings gives a fixed,
predicted pick order; running twice gives identical files.

**Acceptance Scenarios**:

1. **Given** an album with delivered songs, **When** picked with `--count 3`, **Then** the first pick is the lowest
   number and each next pick maximises the smallest distance to those chosen (ties: the lower number).
2. **Given** `--m3u`, **When** picked, **Then** "0 Play first.m3u8" lists the copies in pick order.
3. **Given** a pick, **When** its READ ME and record are read, **Then** they say "picked because they differ most" and
   "nobody has listened", contain no quality words, and the record holds the rule, the weights and each song's inputs.

---

### User Story 2 - Remaking never deletes (Priority: P1)

A later pick moves copies that are no longer chosen, and the previous READ ME, record and playlist, into "earlier picks";
nothing is deleted and album song folders are never touched.

**Independent Test**: Pick 2, then pick 1 of a different album state: the dropped copy is in "earlier picks" with its
bytes; no file anywhere disappears.

### User Story 3 - Remade at milestones (Priority: P2)

With `--milestones`, the pick runs only when the delivered count has reached 20, 40, 80, 120, 160 or 200 and that
milestone is above the last recorded pick; otherwise it reports "not due" and writes nothing.

### Edge Cases

- No delivered song: `factory.pick.empty`, nothing written.
- Fewer songs than the count: all songs are picked.
- A song folder without delivery.json (made by hand) is skipped, and listed in the record as skipped.
- A copy open in another program cannot be moved: it stays, and the record lists it under `not_moved`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** `factory pick ALBUM [--count N (default 20)] [--m3u] [--milestones] [--json]` reads every album folder holding
  a factory delivery record; per song: number, title, tempo (from its record), family (the idea part of the folder name),
  metre (the first time signature of its latest delivered MIDI), tuning (industrial, from its record; else none).
- **FR-002** Distance: min(|tempo difference| / 30, 2) + 1 if families differ + 1 if metres differ + 0.4 if tunings
  differ. Start: the lowest number. Next: the song with the largest smallest distance to those chosen; ties to the lower
  number.
- **FR-003** "0 Play first" gets copies "NNN Title.mid" of each chosen song's latest MIDI; READ ME.txt; picks.json
  (`mg.factory.picks/1`: rule text, weights, count, delivered count, songs with their inputs in pick order, skipped,
  not_moved); with `--m3u`, "0 Play first.m3u8".
- **FR-004** Before writing, copies not chosen again and the previous READ ME, record and playlist move into "earlier
  picks" (a name already there gets " - before N" with N the delivered count); nothing is deleted.
- **FR-005** READ ME lines: "PLAY THESE FIRST", "Picked because they differ most, not because someone judged them;
  nobody has listened yet.", "The numbers below are the inputs of the pick, not a judgement of the songs.", then per song
  "NNN Title. BPM bpm, FAMILY[, in METRE][, TUNING]. Listen at TIMES." with TIMES from its notes' "Listen for" lines.
  No quality words (the MG-3663 list).
- **FR-006** `--milestones`: due = the largest of 20, 40, 80, 120, 160, 200 not above the delivered count; runs only when
  due is above the last record's `made_at`; the record keeps `made_at`.
- **FR-007** Offline; deterministic; album song folders are only read.

### Key Entities

- **Pick record** `mg.factory.picks/1` (FR-003).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** The planted album gives the predicted order in 100% of runs.
- **SC-002** Zero files deleted by any pick in tests.
- **SC-003** Zero quality words in READ ME and record.

## Assumptions

- Scale is not in the factory record (the harness took it from its brief pool), so it is not an input; recorded as a gap
  for the brief-driven path. Audio copies are made only when a WAV of the same name lies beside the MIDI.
