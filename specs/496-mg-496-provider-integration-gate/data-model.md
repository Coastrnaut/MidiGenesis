# Data model: MG-496 Provider integration gate

No stored data of its own; the gate reads existing records.

## Durable fingerprint (computed)

Canonical text of: every event (kind, subject, payload), every provider ledger attempt (id, state, charge), every audit
row (seq, attempt, outcome, tools, codes, hashes), every journal attempt and entry (state, link, resolution), every
branch (name, kind, head), every proposal and candidate (id, status, hashes). Compared byte for byte before close and
after reopen.

## Gate report (one JSON line, printed)

```json
{"schema":"mg.provider.gate/1",
 "network":{"transport_attempts":0,"host_lookups":0,"network_objects":0},
 "model":{"exchanges":[{"provider":"claude-mock","mock":true,"count":N},{"provider":"qwen-mock","mock":true,"count":M}],
          "real_provider_calls":0},
 "refusals":{"consent":n,"budget":n,"tool.unknown":n,"locked":n,"bounds":n},
 "durable":{"events":n,"ledger_attempts":n,"audit_rows":n,"journal_attempts":n,"proposals":n,"tool_loop_records":n,
            "identical_after_reopen":true},
 "real_smoke":"owner_pending"}
```
Network fields are deltas of the MG-292 transport counters over the whole gate.
