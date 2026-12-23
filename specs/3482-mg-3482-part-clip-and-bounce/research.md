# Research: MG-3482

## R1 How the audition is made
- Decision: render a copy of the song holding only the chosen track (tempo and metre kept) with audio::render, take the
  frames from the section's start time for lead-in-free length section + tail, pad with silence when the render ends
  sooner, and put lead-in silence in front.
- Rationale: the part sounds exactly as in the song (same timing, same instrument); the length is exact by construction.
- Alternatives: render the clip composition alone - its tempo map would only be the tempo at the section start, so a
  tempo change inside the section would change the length; renderRegion - refuses frames past the end of the render.

## R2 Clip timing
- Decision: clip notes are moved earlier by the section's start tick; the clip carries the tempo and metre at that start.
- Rationale: a DAW clip starts at its own beginning; AC-1 compares notes after the shift.
