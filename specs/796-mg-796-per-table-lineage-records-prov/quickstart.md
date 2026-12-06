# Quickstart: Per-table lineage records (PROV)

```bash
python -I scripts/experiments/evidence.py lineage write out/r6-pipeline/<run>/bundle.zip --tables tables.json
python -I scripts/experiments/evidence.py lineage query T1 --lineage out/r6-pipeline/<run>/lineage
python -I scripts/experiments/evidence.py lineage check out/r6-pipeline/<run>/bundle.zip
```

Expected: `written`, the chain of T1, `lineage_ok`. Tests:
`ctest --preset agent-ninja-release -R "^(governance\.r6_lineage_chain|governance\.r6_lineage_check|governance\.r6_lineage_prov_schema)"`.
