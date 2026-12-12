# Research: DAW report schema 2 and exact comparator

## R1 Position unit and tolerance
- Decision: compare positions as whole file ticks, converting host QN with `llround(qn * division)` and accepting only
  `|qn - tick/division| <= 1e-6`.
- Rationale: the report rounds QN to 6 decimals (error <= 5e-7); 1e-6 is twice that and far below half a tick at
  every division up to 500000 (half a tick = 1e-6 at 500000), so one tick of difference can never agree. Integer
  tuples make the multiset compare exact and order-stable. Planning note: "derive tolerance, do not widen it after a
  failure".
- Alternatives: float compare with a per-pair tolerance (needs fuzzy matching, order-dependent); take PPQ compare
  (REAPER may hold the take at its own PPQ).

## R2 Note pairing on the file side
- Decision: first in first out per (channel, key), the oracle's own rule, with the channel kept in the tuple.
- Rationale: `oracle::noteSpans` drops the channel; pairing again in the comparator from the oracle's event list keeps
  the independent reader as the only parser.
- Alternatives: extend the oracle header (shared file of the oracle group, not this feature's).

## R3 Where the new data lives in the report
- Decision: per MIDI item `midi.note_list` and `midi.event_list`, `schema_version` 2 at the report top level.
- Rationale: matches the existing `midi` summaries per take; additive, schema 1 readers ignore unknown keys.

## R4 REAPER API values
- `MIDI_GetNote(take, i)` → retval, selected, muted, startppqpos, endppqpos, chan, pitch, vel.
- `MIDI_GetCC(take, i)` → retval, selected, muted, ppqpos, chanmsg, chan, msg2, msg3; chanmsg 0xB0 CC (msg2 number,
  msg3 value), 0xC0 program (msg2), 0xD0 channel pressure (msg2), 0xA0 poly aftertouch (msg2 key, msg3 value), 0xE0
  pitch bend (value = msg3 * 128 + msg2 - 8192). Source: ReaScript API documentation (reaper.fm/sdk/reascript).
- `MIDI_GetProjQNFromPPQPos(take, ppq)` → project QN, as used by the schema 1 fields.

## R5 Schema 1 byte identity
- Decision: the schema 1 code path is untouched; a committed schema 1 fixture with a `comparison.json` written by the
  pre-feature comparator is re-checked without `--write`.
- Rationale: FR-007 needs a byte proof that does not depend on the local-only `.autonomy/evidence` folder.

## R6 Fixture (hand table)
- SMF format 1, division 480, three tracks.
- Conductor: track name "Odd meter", tempo 500000 us (120 BPM) and meter 7/8 at tick 0, tempo 666667 us (about 90 BPM)
  at tick 1680 (bar 2), meter 4/4 at tick 3360 (bar 3), marker "Verse" at 1680, end of track 5280.
- Track 1 "Keys", channel 0: program 0 at tick 0; notes at bar-local positions with distinct pitches and velocities,
  including two identical notes (same channel, pitch, start, end) and interior notes whose change keeps the pitch range;
  CC 1 values 10, 64, 100; pitch bend -4096, 0, 4095.
- Track 2 "Bass", channel 1: notes, CC 7 value 90, channel pressure 50, poly aftertouch key 40 value 30.
- The exact note table is in data-model.md.
