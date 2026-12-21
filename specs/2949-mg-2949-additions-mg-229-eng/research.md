# Research: MG-2949

## R1. Which catalogue ids are the nine forms?
- Decision: octave = canon_at_octave; inversion = mirror_canon; crab = crab_canon; delayed unison = cnf_delayed_canon;
  at an interval = cnf_interval_canon; diminution = cnf_diminution_canon; augmentation = cnf_augmentation_canon;
  stretto = cnf_stretto; fugal exposition = cnf_fugal_exposition.
- Rationale: catalogue descriptions (src/generators/catalog.cpp) and MG-230 FR-003..FR-008.
- Alternatives: adding new strategies for octave/inversion/crab: rejected, they exist and would change the catalogue count.

## R2. How are leader and follower separated without the generator's help?
- Decision: by the transformation itself. Octave and inversion: walk the notes in onset order; each note not yet taken
  takes its image (start + delay, transformed pitch, duration cut to the span end) from the remaining notes; a note whose
  image starts at or after the span end may stay unpaired; any other unpaired note fails. Crab: every note must find its
  retrograde image among the remaining notes.
- Rationale: a leader always precedes its follower in the forward canons; the retrograde is an involution.
- Alternatives: separating by velocity (followers are quieter): rejected, velocity is not part of the relationship.

## R3. How is "the nearest key pitch" for the mirror canon computed independently?
- Decision: from the pitch q = 2 x axis - p: q itself when it is in the key; otherwise the key pitches at the smallest
  distance below and above; on a tie both are accepted (spec FR-003).
- Rationale: the spec says "the nearest pitch of the key"; an independent rule avoids calling theory::snapToScale.
