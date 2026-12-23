# Research: MG-2546

## R1 Where whole-take readers get choices
- Decision: every reader goes through `activePreferences` (comparison_journey.cpp:81, listening_import.cpp:33,
  revision_request.cpp:243, variant_ranking.cpp:161) or `preferenceSummary`. Filtering whole-take records there keeps all
  of them unchanged.
- Alternatives: change every reader (rejected: more change, same result).

## R2 Payload
- Decision: add `"section"` to the event payload only when set; the schema string stays `mg.candidate.preference/1` (an
  optional field read as absent by MG-504 code; old records have no field). Validation: 1..64 bytes, no CR/LF, label
  present in both candidates' envelope score sections (`loadCandidate(...).envelope.score.sections[].label`).

## R3 Reset
- Decision: the scan's active list holds every choice after the latest reset; the noop check and the retired count use
  it, so section choices are retired and counted, and a reset with only section choices is allowed.
