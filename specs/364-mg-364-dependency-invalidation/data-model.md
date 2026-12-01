# Data model: MG-364 Dependency invalidation

## Read set (`mg.task.reads/1`, stored in `tasks.read_set`)

`{"schema":"mg.task.reads/1","region":{"song":true}|{"song":false,"from":9,"to":16},"plan":bool,"constraints":"all"|[ids],"harmony":bool,"locks":bool,"motifs":"all"|[ids],"notes":"all"|[tracks]|null}`

## Upstream change

chordBars (set of bars), motifs (ids), locks (items `track:X`, `note:N`, `chord:I`, `section:L`, each with track or `*` and bars), noteCells ((track, bar)), constraints (ids), plan (bool).

## Stale reason

`{"kind":"harmony|motif|lock|notes|constraint|plan","detail":"bars 10" | "hook" | "note:12" | "Bass@3" | "tempo" | "plan"}`

## Events

- `task.stale` subject = task id: `{"schema":"mg.stale/1","subject":"task","causingRevision","reasons":[...]}`
- `candidate.stale` subject = task id: `{"schema":"mg.stale/1","subject":"candidate","record":<record hash>,"causingRevision","reasons":[...]}`
