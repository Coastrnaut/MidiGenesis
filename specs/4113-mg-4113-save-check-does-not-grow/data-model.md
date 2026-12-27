# Data model: MG-4113

## WriteScopeReport (mg_core, health.h)

| Field | Type | Rule |
|-------|------|------|
| problems | list of text | one line per damaged or unreadable current version: "branch <name>: version <id>: <code>: <message>"; empty = clean |
| objectsRead | count | version records + stored objects read by the check; database pages not counted |
| branchesChecked | count | branches with a head |

`checkWriteScope(WorkspaceStore&) -> Result<WriteScopeReport>`; an error only when the store cannot be read at all
(the caller treats it as integrity unknown, which refuses the write as today).

## Write path states (studio_host)

| Write check | Guard | Outcome |
|-------------|-------|---------|
| ok, no problems | recheck(Ok) | write proceeds |
| ok, problems | setIntegrity(Problems, problems) + recheck(Problems) | refused `ws.health.corrupt`; the guard's message plus "; first problem: <first line>" (names the branch, version and object) |
| error | recheck(Unknown) | refused `ws.health.integrity_unknown` |
