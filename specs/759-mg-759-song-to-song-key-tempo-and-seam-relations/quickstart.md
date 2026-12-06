# Quickstart: MG-759

1. `ctest --preset agent-ninja-release -R "^(core\.r6_album_relations|core\.r6_album_seams|cli\.r6_album_relations)$"` -> 3/3.
2. In a scratch workspace with an album of three tracks: `midigenesis_ws studio album relations --json` -> outcome
   `measured` (default plan); with `--plan tests/r6/autonomy/album_relations/albums/wrong_key.relations.json` ->
   outcome `fail` on pair 2-3 field key.
