# Contract: midigenesis_ws_mcp tools/list
| Launch | song.propose and song.compose_draft listed | song.propose call |
|--------|--------------------|-------------------|
| no --grant-propose | no | refused: mcp.permission.denied ... candidate.write |
| --grant-propose | yes | runs (as before) |
