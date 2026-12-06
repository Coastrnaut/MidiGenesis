# Contract: `evidence.py lineage`

```text
python -I scripts/experiments/evidence.py lineage write BUNDLE --tables LIST [--out DIR]
python -I scripts/experiments/evidence.py lineage query ID [--lineage DIR]
python -I scripts/experiments/evidence.py lineage check BUNDLE [--lineage DIR]
```

DIR defaults to `lineage/` beside the bundle (the run folder). Records: `<id>.prov.json` (`/` in an id written as `__`),
JSON with sorted keys, two-space indent, LF.

| Command / situation | Exit | stdout |
|---|---|---|
| write done | 0 | `{"schema": "midigenesis.r6.lineage_write.v1", "outcome": "written", "records": N}` |
| check done | 0 | check report, `outcome` `lineage_ok` or `lineage_broken` |
| query done | 0 | `{"id", "chain": [...]}` |
| bad arguments | 2 | none; `error:` line on stderr |
| bundle, lineage folder or query id missing; bundle not a zip | 3 | none |
| table list malformed; a listed result file, its run manifest or a number's field not in the bundle (write) | 5 | none; nothing written |

`lineage_broken` reasons: `structure: <detail>`, `incomplete: <missing link>`, `missing <bundle path>`,
`hash: <entity> <attribute>`. Offline; never writes under docs/lab/paper/.
