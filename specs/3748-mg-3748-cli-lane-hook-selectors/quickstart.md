# Quickstart: MG-3748

```
midigenesis midi-export tests/fixtures/chart/funk-002.mgchart --dialect funk --out a.mid --occurrences a.json
midigenesis occurrences list --sidecar a.json --lane CLAV --midi a.mid        # ids, lane, clavEnd[1], bars
midigenesis occurrences lock --sidecar a.json --lead CLAV --hook "clavEnd[last]" --out l1.json
midigenesis occurrences lock --sidecar a.json --lead CLAV --hook 68..68 --midi a.mid --out l2.json
```
Expected: `l1.json` and `l2.json` list the same hooks; the list shows only "13 Clavinet" rows. Automated: `ctest -R cli.occurrence_selectors`.
