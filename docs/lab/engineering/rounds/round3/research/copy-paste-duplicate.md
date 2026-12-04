# Research notes: MG-422 Copy paste duplicate

Sources: S612, S613 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S612 Ableton Live 12 manual 10.5.1 / 10.5.4 / 10.7.2 | Modifier-drag copies notes; paste goes to the insert marker; Ctrl+D with a loop brace duplicates the enclosed notes after it; Duplicate Time copies a time span | Duplicate right after the material and paste at an explicit destination | Copy-drag only; exact-tick paste; span-length duplicate | `core.pianoroll_clipboard`, `test_layered_roll_clipboard` |
| S613 Logic Pro X help "Copy notes in the Piano Roll Editor" | Clipboard paste at the playhead keeping pitch; Copy MIDI Events copies a range to an explicit destination, number of copies and a track chosen beforehand, with merge/replace/insert modes | Explicit destination bar and explicit target tracks avoid notes landing in the wrong (locked, context) track | Active-track-only paste; pointer-row inference | Mapping cases and refusals |

Design notes (project decisions):

- A paste is the MG-420 Create edit (plus articulation) through the EditSink, so the song allocates new IDs at apply
  and undo is one step; no new edit authority.
- The paste destination is a bar (keeping the group's in-bar offset) rather than an exact tick, so phrases stay
  metrically placed across meter changes; the roll has no playhead of its own yet (S613's playhead is not adopted).
- Mapping refusals never fall back to another track. Merge semantics only (overlaps allowed); replace/insert modes
  (S613) are out of scope.
- Finding while implementing: `TimeMap::tickToBar` returns the bar as `int`, which overflows for ticks near the
  MG-408 limit (2^40) under short meters; the paste range check therefore works on 64-bit ticks only. The time map
  itself is unchanged here (reported to the lead).

## Limits

- No human evaluation of the paste destination rule; automated tests only.
