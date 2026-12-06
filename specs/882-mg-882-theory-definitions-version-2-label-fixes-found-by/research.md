# Research: MG-882

## R1 Amendment or version 3
- Decision: amendment A1 file next to the version 2 definitions.
- Rationale: the version 2 file says "A later change is a version 3 file, never an edit of this one"; the scope allows
  a version 2 amendment unless a frozen sentence must change. No rule sentence changes: the last V6 sentence is read
  as describing the version 1 label (which the frozen version 1 fixtures keep), so V6's rule decides every version 2
  passage. Keeping the version 2 sha256 keeps all 158 labels, the reference and MG-877's target valid.
- Alternatives: version 3 file (rejected: a new sha256 for every label and checker for no rule change); editing V6 in
  place (rejected: breaks the freeze).

## R2 Where the corrected findings come from
- Decision: an explicit constructed table in the generator, typed from the B1/B2 rows and the note lists.
- Rationale: labels are by construction; importing the reference into the generator would make agreement circular.
- Alternatives: copying reference output (rejected, circular).

## R3 Inner-voice exception question
- Decision: labels follow the B2 adjudication for `hn.seventh_held_chord_tone-chorale-k00maj-0180` (T B3 at 3840,
  G3 at 4800 inside V7, G3 over I) and `-k01min-0183` (A B#3 at 960, G#3 at 1920, G#3 over i); the question whether
  TD 9 step 4 (inner voice to degree 5) applies when the voice reaches degree 5 inside the ending span is sent to the
  research recheck.
- Rationale: V8 item 3 keeps step 4, but step 4 tests r, which step 3 defined and V8 item 1 replaced; the
  adjudication found no exception. A change would be a reference or definitions change (out of scope).

## R4 Severity
- Decision: `info` for the melody (M) leading tone on pop passages (V7), `warning` otherwise, as the B2 row reports.
