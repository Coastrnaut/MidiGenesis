# Research: MG-522 MIDI recording

Sources: S605 (Ableton Live 12 manual, 10.5.11 Quantizing Notes) is new. S601 (MIM_DATA timestamps) is reused. The notes are in docs/round3/research/mg-522-midi-recording.md.

## D1: Timing comes from the input clock

- **Decision**: onsets are measured as driver timestamp minus the take origin. The origin is `MidiInputService::clockMs()` at the moment Record starts, which is the same zero as `midiInStart`.
- **Rationale**: S601 defines the timestamp as milliseconds from `midiInStart`, so the timing of a take is independent of delays in the UI event loop.
- **Alternative**: stamping each message on arrival in the Qt thread. Rejected because that adds jitter.

## D2: Quantize is a preview with strength

- **Decision**: grid choices 1/4..1/32 and a strength of 0..100%. Only onsets move, toward the nearest grid line; durations are kept. The preview never edits the song.
- **Rationale**: S605 describes quantizing with an amount that moves notes part of the way toward the grid, so the result need not sound strictly quantized. Previewing before committing keeps the decision with the musician.
- **Alternatives**: quantize on input (rejected: it loses the performance); also quantizing note ends (deferred).

## D3: Additive overdub, one step

- **Decision**: a take is appended to the armed track with fresh ids. Existing notes keep their order and bytes, and `orch::lockViolations` must be empty. It is committed as one `StudioDocument::apply`.
- **Rationale**: the acceptance requires "no overwrite locked material" and "undo exact". Appending never removes anything, and a single apply gives exactly one undo entry or version.
- **Alternative**: replace mode for a region. Rejected because it removes material and is out of scope.

## D4: No silent recording

- **Decision**: recording requires an explicit arm and an explicit start. Input loss stops recording and leaves the take for review. Nothing is kept without Keep.
