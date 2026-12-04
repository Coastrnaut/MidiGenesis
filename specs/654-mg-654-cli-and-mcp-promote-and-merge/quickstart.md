# Quickstart: CLI and MCP promote and merge (MG-654)

```bash
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"   # Total Tests: 2
R6RX='^^(cli\.r6_ws_promote_merge^|mcp\.r6_promote_merge)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Manual walk-through (Qt bin on PATH):

```bash
midigenesis_ws merge W --from idea --into main --json            # preview: target.token, taken, conflicts
midigenesis_ws merge W --from idea --into main --base <token> --apply --json   # one merge version on main
midigenesis_ws merge W --from idea --into main --base <old token> --apply      # exit 7 ws.service.stale
midigenesis_ws promote W --candidate <rev> --hash <hash> --into main --base <token> --apply --json
midigenesis_ws_mcp --workspace W --grant-merge main               # song.merge / song.promote available
```

Expected outcomes: contracts/cli-promote-merge.md and contracts/mcp-promote-merge.md.
