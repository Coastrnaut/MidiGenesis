# Contract: compose on a folder without a song (MG-878, unchanged)

`midigenesis_ws compose DIR ...` on a missing folder: exit 3, ws.cli.not_found; on a folder without workspace.sqlite:
exit 3, ws.cli.not_workspace; both say "nothing was created" and "run create first"; the folder is unchanged.
