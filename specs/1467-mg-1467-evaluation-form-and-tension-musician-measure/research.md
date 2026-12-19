# Research: MG-1467

## R1 Sounding rule
- Decision: overlap (note start < section end and note end > section start) on the score's ticks.
- Rationale: a held pad that rings into the next section is heard there; counting only note starts would report a
  false exit. Alternatives: starts only (the MG-1385 section cut rule): rejected for the reason above.

## R2 Role identity
- Decision: the track's `TrackRole`; parts are tracks in score order, named by `Track::name`.
- Rationale: roles are what the arrangement templates and the musician talk about; several tracks of one role are one
  role in the count.

## R3 Surface
- Decision: core API plus text forms; no new CLI command in this feature.
- Rationale: a new command changes the CLI reference and the interface index; the acceptance test reads the core.
  A later view can print `sectionTextureText` lines unchanged.
