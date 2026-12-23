# Quickstart: check MG-3338

1. Build midigenesis_ws (Release, agent preset).
2. `ctest -R "^(cli\.album_reprise_marks|cli\.r6_album_duplicates|cli\.album_dup_controls|governance\.r6_studio_catalog_docs|governance\.r6_cli_parity)$"`.
3. Expected: the three-song album shows pair A-C clear with its mark honoured and A-B still flagged; the displaced
   mark stays flagged with the located span; albums without marks give the same bytes as before.
