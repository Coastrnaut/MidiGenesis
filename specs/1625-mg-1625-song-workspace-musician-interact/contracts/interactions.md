# Contract: MG-1625

- Audition: same bars for every side; sides differ only by this conflict's choice; staged merge unchanged; no-sound rows
  say "This conflict has no sound to play: <reason>".
- `midigenesis_ws library resolve ID`: when ambiguous, one block per candidate: path, newest version number, versions,
  branches, last edit (JSON: `locations` array). `midigenesis_ws library relink ID PATH`: exit 0 and "linked to PATH;
  no workspace was changed"; refused `ws.library.not_a_location` (exit refused) when PATH does not hold the identity.
- Library JSON: key "linked" only when set; files without it load and re-save byte-identically.
- Empty states: no songs -> "No songs are stored on this computer yet." + New song; no matches -> "No song matches
  \"<text>\"." + Clear search.
