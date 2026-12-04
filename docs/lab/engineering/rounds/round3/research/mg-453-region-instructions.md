# MG-453 Region instructions: research notes

Round 3 research note. One new source (S811) and one registered source (S560) inform MG-453; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S811 | Ableton, Live 12 Reference Manual: MIDI Tools | 11.1 Using MIDI Tools; 11.2 Transformation Tools; 11.3 Generative Tools | Transformations act on selected notes, else the time selection, else the clip loop; generators fill the time selection; with Auto Apply off the result is applied only on request; note changes are undoable. | Chosen notes first (only they may change), otherwise the chosen bars and tracks; additions stay in the bars and tracks; the scope is shown before anything is applied or sent. | Whole tracks (rejected: unrelated edits); notes only (rejected: no additions). | `core.region_instructions` scope oracle and patch matrix; `test_region_instruction_panel` |
| S560 | Ableton, Live 12 Reference Manual: Editing MIDI | 10.1 MIDI Note Editor layout | The note editor works on a selection within the visible clip region. | The roll selection (bars, tracks, notes) is the natural input of an instruction. | Free-text bar references only (rejected: error prone). | `test_region_instruction_panel` (setBars/setTracks/setChosenNotes) |

Decisions without an external source:

- The payload contains only in-scope notes (plus notes sounding into the range, marked context only), the overlapping
  chords, tempo, metre and key; everything else is counted, never included (section 6 context minimization).
- Results are checked by the MG-362 checker (bars, tracks, footprint, locks including MG-443 region locks) plus the
  chosen-note rule; no second checker.
- Instructions are immutable records naming the song version they were written against.

Limitations:

- The panel is not yet fed by the layered piano roll selection (it exposes setChosenNotes/setBars/setTracks).
- Nothing here sends the payload; consent, routing and the payload inspector are MG-484/486/487.
- No user study; automated tests only.
