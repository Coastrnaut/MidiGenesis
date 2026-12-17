# Commands: MG-3669

| Command | Output | Exit |
|---|---|---|
| `midigenesis_ws factory run ... --detach` | `runner pid N` and `watch: midigenesis_ws factory watch --run DIR` | 0; 2 `factory.detach_failed` |
| `midigenesis factory run ... --detach` | `{"error":{"code":"factory.route_unavailable",...}}` naming midigenesis_ws | 7 |
| `factory run` while a live runner holds the lock | `factory.runner_busy` | 2 |
| `factory watch --run DIR [--once] [--stall-minutes 1..240]` | `counts: replied N, ...` then new event lines; `STALL N minutes ...` | 0 done, 3 needs a person, 4 paused/release, 5 stopped, 6 stalled |
| `factory status --run DIR --attention [--json]` | one line per item `<what>  next: <command>`, or `nothing needs a person` | 0 |
