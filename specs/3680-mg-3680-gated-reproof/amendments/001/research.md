# Research: MG-3680 amendment 001

## R1. How events are listed for the ordered-event and control comparisons

- **Decision**: a small raw lister of Standard MIDI file events inside factory_reprove.cpp. For each track it lists
  every event with its absolute tick and its full status and data bytes. Running status is written out in full. The
  end-of-track marker is left out. All tracks are then merged by tick, then track, then position in the track.
- **Rationale**: the comparison must see every byte difference the re-export can make: credit text, meta events,
  system-exclusive events and controls. The lister reads only inside each track's declared length. It stops with
  "unparsed" on a malformed file, so a broken archive cannot run past its buffer.
- **Alternatives considered**:
  - **midi/smf_canon.h (MG-3572)**: its canonical listing leaves out text, sysex and several metas on purpose, because
    it is a byte-independent parity view. Here that would hide credit and conductor differences.
  - **Reusing factory_parity.cpp's `withoutConductorText`**: it is file-local. The raw lister gives the conductor state
    directly: equal, credit only (equal once FF 01 text events are left out of track 0), or differs. So nothing is
    copied.

## R2. Where the re-export file is written

- **Decision**: `reexport/<id>.mid` inside the new report folder. It is written before reprove.json is placed.
- **Rationale**: both versions are preserved (the handoff: "Preserve both versions"). Nothing reaches made/scored or a
  song folder. The report folder is already new and write-once (MG-3680 FR-010).
- **Alternatives considered**: no file at all, with hashes only. That was rejected because Music needs the bytes to
  recompute scores.

## R3. How census categories are carried

- **Decision**: an optional `census` list on every item, drawn from the fixed set: invalid, pending, revoked, copy,
  broad, mismatch, historical, cited. Rows with nothing to re-prove become a new `record` kind with a required reason.
- **Rationale**: the eight labels are exactly the populations named in action 27. A label never changes how an item is
  re-proved; it only groups the counts. `record` makes an unreprovable row visible as quarantined, so it is never left
  out.
- **Alternatives considered**:
  - **Free-text labels**: rejected, because typos would split counts silently.
  - **A separate census command**: rejected, because the dispositions must come from the same gated run.

## R4. The census.tsv format

- **Decision**: a header plus one row per result. The columns are item, kind, labels, state, codes, made, scored,
  reproved, historical_maker, historical_scorer and purpose. Fields are separated by tabs, empty values read `-`, and
  tabs and line breaks inside values become spaces. Rows follow plan order, with one row per attempt for songs.
- **Rationale**: Music's ledgers are TSV, so the rows can be joined by item id without parsing JSON.

## R5. Is the re-export id safe as a file name?

- **Decision**: a re-export id must match `[A-Za-z0-9._-]+`, must not be `.` or `..`, and must be at most 128
  characters. Otherwise the plan is refused with `factory.usage`.
- **Rationale**: this blocks path traversal out of the report folder and makes the file name the id.
