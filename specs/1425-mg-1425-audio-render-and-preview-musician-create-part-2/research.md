# Research: MG-1425

## R1 Where to swap preview audio
- Decision: inside `PcmSource::readData` at the wrap (frame reaches loop end while looping), before the first sample of the next pass is copied.
- Rationale: the read loop is the only place that knows the exact sample of the wrap; swapping there makes "old until the end, new from the
  start" exact to the sample and needs no stop.
- Alternatives: timer-based swap in the transport (rejected: lands mid-pass); stop + reload (rejected by AC-2).

## R2 Streaming material
- Decision: refuse a queued swap for streamed songs (`transport.swap_unsupported`).
- Rationale: the stream worker renders from the composition it started with; swapping it at a wrap needs a second worker. Loop auditions of long
  songs still play; swaps there are a later id if wanted.

## R3 External pass schedule
- Decision: a pure function builds one pass; the service replays it per pass with its start at `firstStart + k * length` on its clock.
- Rationale: testable without Qt; no drift because pass starts are computed, not accumulated from late pumps.
- Note-off clipping: a note starting in the region and ending at or after the end gets its note-off at exactly the loop length. Messages at or
  after the loop length are dropped. Note-offs of notes struck before the region are dropped (nothing of them was struck in the pass).

## R4 Wrap release
- Decision: before the first message of a new pass, send note-offs for every note the service still records as sounding (normally none, since
  the pass ends with its clipped note-offs); the full safe reset stays for stop only, so the device keeps its controllers across passes.
