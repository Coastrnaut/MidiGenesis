# Contract: occurrence lock and lock check (MG-3687)

```text
midigenesis occurrences lock --sidecar SIDECAR.json --lead LANE --hook LOGICAL_ID [--hook ...]
    [--anchors ANCHORS.json --phrase ID [--phrase ...]] --out LOCK.json
midigenesis occurrences lock-check --lock LOCK.json --join JOIN.json [--join ...] [--out FILE.json]
```

Exit codes:
- 0: written, or pass.
- 5: refused. lock-check still prints, or writes, the check record.
- 2: usage.
- 3: input or output (unreadable file, `--out` exists).

Codes:
- `chart.lock.invalid`. On lock: an unknown or duplicate id; a lead lane not in the sidecar; a hook outside the lead
  lane (and outside every named phrase's lane); a phrase that is missing or has a role other than hook, answer or quote;
  a file that is not a sidecar or not anchors. On lock-check: a malformed lock or join.
- `chart.lock.stale`. The join chain does not start at the lock's sidecar, or a join's before is not the previous
  join's after.
- `chart.lock.occurrence_changed`. A join occurrence whose `logical_before` is locked. Every such occurrence is listed
  in `changed`.
- `chart.lock.untraced`. Runner only: a step changed the chart without an edit trace.

Lock `mg.chart.occurrence-lock/1`:
{schema, id_scheme: "mg.occurrence.id/1", sidecar_sha256, lead, hooks: [{logical_id, lane}], anchors: null |
{sha256, phrases}}

Check `mg.chart.lock-check/1`:
{schema, lock_sha256, status, code, joins, changed: [{logical_id, kind, occurrence_id, lane, section}]}

Output is deterministic: the same inputs give the same bytes.

Review plan field (opt-in): `"occurrence_lock": {"path": "...", "sha256": "<64 hex>"}`.
- When it is present, each candidate is checked before scoring. A refusal fails the candidate with the code at the
  start of its reason.
- When it is absent, nothing changes.
