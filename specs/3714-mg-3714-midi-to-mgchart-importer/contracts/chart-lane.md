# MGChart: header.lane (CHART 3)

`LANE <lane code> channel=<1..16> [program=<0..127>]`

- Where: header, CHART 3 only, before the first PAT or SECTION. Elsewhere, or in CHART 2 or 1, it is the read error
  it always was.
- Refused (read error, chart.read.other): unknown lane, a second LANE line for one lane, channel outside 1..16, program
  outside 0..127, unknown option, missing channel.
- Effect: the lane's notes, controllers and bends use that channel; with program, the lane's track gets one program
  change at tick 0 right after its track name. The score view (composition) gets the same channel and program.
- Charts without LANE lines: byte-identical MIDI.

# MGChart: PPQ and MAP (CHART 3)

See docs/mgl/chart.md, "Imported songs: LANE, PPQ and MAP". PPQ 480 and charts without MAP lines build exactly as
before. Zero-length TAKE notes (CHART 3) write the note-off after the note-on at the same tick.
