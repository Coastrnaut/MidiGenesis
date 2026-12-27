# Contract: key pressure in a lane export

For a lane with a note map, every key-pressure event of a part is written on the key the map gives that part's notes of that key; time and value are kept. Events on unmapped keys, channel pressure, bends and controllers are unchanged. The lane report, its JSON (`mg.lane_export` version 1) and the `export.lanes` output schema do not change. Without a map the file bytes are those of the base build.
