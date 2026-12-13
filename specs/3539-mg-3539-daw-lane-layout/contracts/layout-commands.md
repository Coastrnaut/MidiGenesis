# Contract: layout commands

```text
midigenesis lanes list [--dir DIR]
midigenesis lanes show LAYOUT [--json]
midigenesis lanes check FILE.json
midigenesis lanes copy LAYOUT --out FILE.json [--name NAME] [--title TEXT] [--replace]
midigenesis lanes set FILE.json --lane N [--name T] [--description T] [--roles A,B] [--drums A,B] [--words "A,B"] [--color #RRGGBB|none] [--range LOW-HIGH|none]
                                [--map 36=24,38=26|none] [--switches "24:staccato:Mute,25::Open:open"|none]
midigenesis lanes remove FILE.json --lane N
```

`LAYOUT` is a shipped name or a file. Keys are numbers or names such as C1 (middle C is C4). `set` with a new number adds the lane and then needs
`--name`. A key switch is `key:articulation:name:word`; articulation or word may be empty, not both.

Exit codes: 0 done; 2 usage; 3 file cannot be read or written, or exists; 4 not JSON; 5 the layout is refused (`layout.*` code with lane and field).
