# Contract: strict and salvage restore (core, Qt-free)

| Source | Strict restore | Salvage |
|--------|----------------|---------|
| no damage | as today | new song with every version; lost 0 |
| some versions damaged | refused (`ws.restore.content`), nothing created | new song with intact versions; report lists the lost |
| a version's row is gone | refused (`ws.health.*` or `ws.restore.content`) or, when nothing damaged is found, as today | new song with the others, also those before it; the report names it with what is still known (`ws.store.version_missing`) |
| a record, a list or a number is damaged | as today | every version that can be read; the report says that records can't be read or that more may be missing |
| the versions or the branches can't be listed | refused | `ws.salvage.open`, nothing created |
| every version damaged | refused | `ws.salvage.nothing`, nothing created |
| does not open | refused | `ws.salvage.open`, nothing created |
| target exists | `ws.restore.exists` | `ws.restore.exists` |
| target inside the source's folder | `ws.restore.target` | `ws.restore.target` |

Guarantees: the source is opened read-only and its bytes do not change; saved + same as before + lost = total; no paths in the report or
event; no network.
