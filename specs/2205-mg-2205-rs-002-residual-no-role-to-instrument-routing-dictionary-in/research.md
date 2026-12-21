# Research: MG-2205

## R1 Apply before or after the channel plan
- Decision: apply the dictionary to a copy of the song (track channel and program), run the unchanged planned export, then
  refuse if the plan moved a lane off its dictionary channel.
- Rationale: the channel plan keeps lanes that already fit (MG-3591 FR), so a valid dictionary passes through untouched;
  a clash is reported instead of being "fixed" against the musician's map.
- Alternatives: a plan option that pins channels (changes MG-3582's contract; rejected).

## R2 One entry per role, not per track
- Decision: per role, as the ledger says; all tracks of a role share the entry. Per-track overrides are a later id.

## R3 Numbers 1-based in the file
- Decision: channel 1..16 and program 1..128, as DAWs show them; converted to 0-based internally.
