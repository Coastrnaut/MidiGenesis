# Research: RP-213

## D1. Residue = relations E41 does not name, plus components newer than its list
- Decision: Each row names the E41 relation it differs from; components are enumerated at run time from the release-candidate catalog minus the E41 component list (R6-140).
- Alternatives: Repeating E41 relations (rejected: steer12-6 row 10 says "so no frozen design is repeated").

## D2. Planted inputs from committed dev fixtures
- Decision: The 4 album fixtures (blob hashes recorded) plus one transform each; the violating control is a transform that breaks the relation on purpose (for example a pitch remap declared invariant).
- Alternatives: MIDI-lane or RC1 songs (rejected: not readable before T6, and RC1 records are not inputs).

## D3. Detectable rate by rule of three
- Decision: 200 generated cases per relation and component class gives 3/200 = 0.015.
- Alternatives: 1,000 cases as E41 (rejected: P3 feature, $0, offline time budget).

## D4. One file, fixed part and report part
- Decision: The relation list part is fixed at the research lead commit; after it only the Report heading and below may change (checked with git diff).
- Alternatives: Separate report file (rejected: owner aim of fewer docs).

