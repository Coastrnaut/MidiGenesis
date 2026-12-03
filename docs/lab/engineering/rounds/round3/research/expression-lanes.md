# Research notes: MG-424 Expression lanes

Sources: S616, S617 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S616 MIDI Association, MIDI 1.0 Control Change Messages | CC 64 off at <= 63, on at >= 64; 0/32 bank select; 6/38 data entry; 96-101 increment/decrement and NRPN/RPN selection; 120-127 channel mode messages; 1 modulation, 11 expression | Exclude state-changing numbers from drawable lanes; sustain as 0/127 | Allow every number; duplicate the policy list | `core.pianoroll_expression`, `test_expression_lane` |
| S617 Ableton Live 12 manual 27.4 (27.1, 27.2.2) | Controller envelopes per controller (up to 119, plus pitch bend), drawn as steps or breakpoints, grid-following drawing, clear envelope | Grid-step line drawing over the note timeline with span erase | Breakpoint curves; freehand per-pixel points | Line drawing, span oracle, erase |

Design notes (project decisions):

- One authority for reserved controllers: `exporter::isReservedController` (MG-295); lanes are limited to 0..119 like
  the export's articulation controllers. The test compares acceptance for all 128 numbers with that function.
- Event order: song controls stay sorted by (tick, type) exactly as `Track::sortEvents`; the SMF writer ranks program
  change < control change < pitch bend = pressure < note-off < note-on at equal ticks and is stable, so the written
  file keeps the song order and writes controllers before note-ons; the test re-reads the written file to prove it.
- Articulation remains a per-note attribute edited with the ArticulationSet note edit; the production export's
  keyswitch and controller maps consume it unchanged (counts compared with an independent change count).
- A separate expression edit with a default-refusing sink entry keeps every existing EditSink implementation valid.

## Limits

- No import into a DAW and no listening were performed; file-level checks only.
