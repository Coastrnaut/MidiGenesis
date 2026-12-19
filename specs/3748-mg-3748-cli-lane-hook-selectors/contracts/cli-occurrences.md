# Contract: occurrences lock / occurrences list (MG-3748)

```
midigenesis occurrences lock --sidecar SIDECAR.json --lead LANE --hook ITEM[,ITEM...] [--midi EXPORT.mid]
                             [--anchors FILE.json --phrase ID[,ID...]] --out LOCK.json
midigenesis occurrences list --sidecar SIDECAR.json [--lane LANE] [--midi EXPORT.mid]
```

- LANE: a lane code of the sidecar's dialect (BASS, CLAV, ...) or an exact track name in the sidecar.
- ITEM: logical id `L<16 hex>` | `NAME` | `NAME[K]` | `NAME[last]` | `A..B` (1-based bars, inclusive; needs `--midi`).
- `--midi` must be the export the sidecar describes (SHA-256 equal to `midi_sha256`).
- lock output: unchanged `mg.chart.occurrence-lock/1`; `lead` is the track name.
- list output (stdout), one line per row in sidecar order: `logical_id<TAB>lane<TAB>NAME[K]<TAB>bar` (`-` when absent), last line `N notes`.
- Exit codes: 0 ok; 2 bad argument (unknown lane, bad item, item selecting nothing, missing or mismatching --midi, unknown option); 3 file I/O or existing --out; 5 lock refused by a rule (chart.lock.invalid other than the above).
