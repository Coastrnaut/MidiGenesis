# Research: MG-1453
- Decision: build the reorder from MG-437 section moves (FollowSection). Rationale: moves already carry notes, chords, controllers and key changes and enforce locks and metre. Alternative: new bar-shuffling code (duplicates MG-437, loses lock rules).
- Decision: move `permutedSections` to a public mgl helper. Rationale: the metamorphic `reorderSections` forbids moving the first section; the musician may. Alternative: copy the function (duplicate code).
- Decision: refuse when plan and score sections do not match. Rationale: silent plan detach would break "restores the plan". Alternative: detach (rejected).
