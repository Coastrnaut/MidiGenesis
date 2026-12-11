# MG-1147 fixture sets (synthetic, hand-made; no copied music)

Two disjoint sets of 16 F16 window snapshots (4 tracks x 4 sections) for `gen.replay_no_cache` and
`gen.mock_f16_complete`. Each `set-*/windows.json` holds:

- `snapshots`: the 16 validated snapshots (cell id, window id, window index, eight pitches, shared facts); the test
  serializes each one and stores it by its sha256, so no snapshot hash is shared between the sets (different cell ids
  and pitches);
- `calls`: the scripted call per window (tool `window_pitches`, arguments `{"window": id}`; the same arguments in both
  sets, so a planted cache hit from set A answers set B's call);
- `seed`: the run seed of the set.

The pitches are random integers in 36..83 from a fixed generator seed (11 for A, 29 for B). Not a study protocol.
