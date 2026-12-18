# Quickstart: MG-3687 occurrence lock

1. Export the parent with its sidecar:
   `midigenesis midi-export parent.mgchart --dialect funk --out p.mid --occurrences p.occ.json`
2. Pick the hook's logical ids from `p.occ.json` (rows in the lead lane), then make the lock:
   `midigenesis occurrences lock --sidecar p.occ.json --lead Lead --hook L... --out lock.json`
3. Morph, then export with lineage and join:
   - `midigenesis chart-morph ... --out child.mgchart > result.json`
   - `midigenesis midi-export child.mgchart --dialect funk --out c.mid --occurrences c.occ.json --lineage-sidecar p.occ.json --lineage-trace result.json`
   - `midigenesis occurrences join --trace result.json --before p.occ.json --after c.occ.json --out join.json`
4. Check the lock: `midigenesis occurrences lock-check --lock lock.json --join join.json`.
   - It exits 0 when no hook changed.
   - It exits 5 with `chart.lock.occurrence_changed` when a hook changed.
5. In a review, set the plan's `occurrence_lock` to {path, sha256} of lock.json. Refused candidates are never scored.

Tests: `ctest -R "occurrence_lock|occurrence_sidecar|midi_export_occurrences|chart_review|cli.chart_accept"`.
