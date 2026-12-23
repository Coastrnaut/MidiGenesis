# Research: MG-4188

## R1: Where the entries live
- Decision: the existing "remarks" list of post.json (objects, after filledRowRemarks) and of the rebuild event data
  (strings), written only when not empty.
- Rationale: MG-4253 put drum-row remarks there at 45f754ec7a; records without remarks stay byte-identical (AC-3);
  checkRecord already accepts both; no schema change.
- Alternatives: a new event kind (rejected: changes the chain of every remarked song and needs a reader change in
  checkRecord); record.json (rejected: written once before the first send).

## R2: Where the count comes from
- Decision: the chart check of the filed chart already run by the post step; a count per finding added beside
  `filledRows` (notes the mark or line concerns, controls for the control codes).
- Rationale: one reading, the same one midi-export uses; MG-4187's findings arrive in the same list once merged.
- Alternatives: parsing the message text (rejected: wording is not a contract); re-expanding in the factory (rejected:
  a second reading).

## R3: factory_run.cpp
- Decision: not touched. The run's summary is the song list (factory_songs) and the CLI's warning lines; the per-code
  total is computed from the song list.
- Rationale: acd7d6cb6add149d6 owns factory_run.cpp and waits for its build; no need to write to it.

## R4: Which codes
- Decision: exactly `isUnplayedControlCode` (the export's unplayed_controls list), so MG-4187's four new codes follow
  without a second list; notes (`chart.note.*`) are left out.

## R5: Order of work
- Decision: merge 45f754ec7a into the branch first (it changes factory_post.cpp, factory_rebuild.cpp and
  factory_songs.cpp), resolve chart_codes.cpp and chart_check.cpp against MG-4187 in that merge, then implement.
