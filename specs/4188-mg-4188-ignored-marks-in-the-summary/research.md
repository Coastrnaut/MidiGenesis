# Research: MG-4188

## R1: Where the entries live
- Decision: the existing "remarks" list of post.json (objects, after filledRowRemarks) and of the rebuild event data
  (strings), written only when not empty.
- Rationale: MG-4253 already puts drum-row remarks there; records without remarks get no new field or event (AC-3);
  checkRecord already accepts both; no schema change.
- Alternatives: a new event kind (rejected: changes the chain of every remarked song and needs a reader change in
  checkRecord); record.json (rejected: written once before the first send).

## R2: Where the count comes from
- Decision: the chart check of the filed chart already run by the post step; a count per finding added beside
  `filledRows` (notes the mark or line concerns, controls for the control codes).
- Rationale: one reading, the same one midi-export uses.
- Alternatives: parsing the message text (rejected: wording is not a contract); re-expanding in the factory (rejected:
  a second reading).

## R3: factory_run.cpp
- Decision: not touched. The run's summary is the song list (factory_songs) and the CLI's `note` lines; the per-code
  total is computed from the song list.
- Rationale: acd7d6cb6add149d6 owns factory_run.cpp and waits for its build; no need to write to it.

## R4: Which codes
- Decision: exactly `isUnplayedControlCode` (the export's unplayed_controls list), five codes, without a second list; notes,
  MG-4187's seven among them, are left out.

## R5: Order of work
- Decision: merge the base (plan.md) into the branch first (it changes factory_post.cpp, factory_rebuild.cpp and
  factory_songs.cpp), resolve chart_codes.cpp and chart_check.cpp against MG-4187 in that merge, then implement.
