# Research: section delete

- **Decision**: carry settings over the cut. **Rationale**: a song states tempo, instrument or pedal once and relies on it until the next
  change; removing the bars with the change would alter every later section. **Alternatives**: removing them silently (what
  shortening a section does today, unchanged here), or leaving tempo changes at their old ticks (what move and duplicate do): both leave
  later music with the wrong tempo.
- **Decision**: instrument and bank select (controllers 0 and 32) are one group, and parameter select with data entry (6, 38, 96 to
  101) is another: when one member changed, the last value of every member set inside the bars is carried, in its original order. **Rationale**: a bank alone has no
  effect until the next program change, and a data value means nothing without its parameter number.
- **Decision**: key pressure and controllers 120 to 127 are not carried. **Rationale**: they act once or on one sounding note.
- **Decision**: refuse when a locked range of bars would change, with the same comparison the workspace uses at commit. **Rationale**: the
  workspace would refuse the commit anyway; the preview must not promise what the commit refuses.
- **Found in the code**: no command line or MCP tool performs section edits; songs have no lyrics; sections are the only markers.
- **Limit, not changed here**: at any tick but 0 the song model and the MIDI export place a program change before a bank select of the same tick. A bank
  and program carried to the cut therefore need the next program change before the new bank sounds.
