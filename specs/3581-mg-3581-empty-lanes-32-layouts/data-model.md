# Data model: MG-3581

- **LaneSpec**: name (any text, may repeat), role (a track role), program (0..127, shown 1..128).
- **Lane layout**: ordered LaneSpecs, 0..32. Declaring it appends one empty Track per spec (new ID, the spec's name, role, program, a starting channel, engine empty).
- **ImportOptions**: keepEmptyLanes (default false).
- **Empty lane**: Track with no notes and no controls.
