# Research: A contextual action works on the bars that the window shows as selected

- **Decision**: remember the newest part instead of clearing the other one. **Rationale**: Esc brings the older part back, and a range with the notes chosen before is a state that
  other panels use. **Rejected**: writing the range's notes into the chosen notes (bars without notes would fall out of the target, and the old choice would be lost).
- **Decision**: a cause for each setter. **Rationale**: the timeline sets the range again after every song change; "the last call wins" would make an edit of a note turn the bars
  into the newest choice. **Rejected**: comparing fingerprints, because they change with every edit; "only an effective change counts", because the same bars dragged again after a
  click on a note would not count.
- **Decision**: the roll reports a choice apart from a change. **Rationale**: the change signal also comes from repaints, hidden rows and scope changes. **Rejected**: a flag that
  the editor asks for after the signal; a click that changes nothing sends no signal.
- **Decision**: a press on a note that is already selected counts at the release without a drag. **Rationale**: a drag there moves the notes of the bars, which is an edit.
- **Decision**: the range's tracks with a note starting in the bars, else all of them. **Rationale**: a section covers every lane, so an empty Lead would get new notes that nobody
  asked for. **Rejected**: the selected lanes, which a click on a section doesn't change.
- **Decision**: the toolbar stops at a locked newest part. **Rationale**: the next target is one the person didn't choose last, up to the whole track. The menu still offers each.
- **Decision**: the newest part isn't stored. **Rationale**: records and fingerprints made before must stay equal; the target kind, bars and tracks already say what was asked.
- **Open**: none.
