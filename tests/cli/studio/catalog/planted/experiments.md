# Planted experiment entries (MG-684, governance.r6_studio_catalog_covers_entries)

Fixture only: R6-901 is a passed feature, R6-902 a pending one (see ledger.json and id-map.json beside this file).

## E01

- **Features**: R6-901
- **Design (arms, baselines, ablations)**: P1 runs `studio nosuch run --json` (unregistered; every owner passed).

## E02

- **Features**: R6-901
- **Design (arms, baselines, ablations)**: P2 runs `midigenesis bench --json` (not a legacy midigenesis command).

## E03

- **Features**: R6-902, R6-901
- **Design (arms, baselines, ablations)**: P3 runs `studio planned thing --seed 1` and `studio alt one|two` (owner R6-902 pending).

## E04

- **Features**: R6-901
- **Design (arms, baselines, ablations)**: P4 runs `studio info --input <song>`, `midigenesis_ws studio do branch.list` and `midigenesis analyze song.mid`; prose mentions of the studio host executable are not references.
