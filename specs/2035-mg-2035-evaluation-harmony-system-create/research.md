# Research: MG-2035

## R1 Local key per section

- Decision: estimate the key of a section from a copy of the song holding only the notes whose onset lies in the
  section (or window), with the declared key and key changes removed, through the existing notes-only estimator
  (`estimateKeyWith`, KeyMode::NotesOnly). Use it when defined and not tied; otherwise, or when a declared key change
  covers the section, use the MG-1985 key choice (`keyInForce`).
- Rationale: reuses the frozen estimator without editing it; a declared key change is a stated fact and wins.
- Alternatives: a sliding-window key tracker (new estimator, outside scope); reading every section in every key
  (ambiguous output).

## R2 Three-voice split

- Decision: continuity assignment with pitch order kept inside an onset group, ties to the outer voices
  (spec Clarifications). Polyphony 2 keeps the existing `splitVoices`; polyphony 3 uses the new split; 4 or more keeps
  `cp.texture` (only when tracks are named, as today).
- Rationale: the inner voice is the one never checked today; continuity follows how a part is heard.
- Alternatives: strict pitch-order lanes at every moment (crossing voices swap names, hiding parallels).

## R3 Drop3 on three voices

- Decision: drop 2 and 3 (second and third voices from the top down an octave each).
- Rationale: on a triad, dropping only the third voice from the top equals spread (lowest voice down) and dropping the
  second equals drop2; drop 2 and 3 is the standard jazz voicing named after the voices it moves and gives a fifth
  distinct shape. Close {G4 E4 C4}, open {E5 G4 C4}, drop2 {G4 C4 E3}, spread {G4 E4 C3}, drop3 {G4 E3 C3}.
- Version change: a plan using VOICING DROP3 on triads compiles to different notes from this revision on; four-voice
  chords are unchanged.
