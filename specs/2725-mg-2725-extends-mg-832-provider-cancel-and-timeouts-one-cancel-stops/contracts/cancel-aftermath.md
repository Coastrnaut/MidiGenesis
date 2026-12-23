# Contract: MG-2725 cancel aftermath

## 1. Critique round record (`mg.critique.round/1`, optional additions)

Written for every round evaluated after this feature; absent in MG-374-era records. Readers MUST accept their absence.

```json
{
  "revision_count": 2,
  "note_diff": {
    "added": 1, "removed": 0, "modified": 2, "cut": false,
    "changes": [
      {"kind": "modified", "track": "Bass", "bar": 3, "beat": 1, "fields": ["velocity"],
       "before": {"pitch": 40, "start": 5760, "duration": 480, "velocity": 70},
       "after":  {"pitch": 40, "start": 5760, "duration": 480, "velocity": 84}},
      {"kind": "added", "track": "Lead", "bar": 4, "beat": 3,
       "after": {"pitch": 67, "start": 8640, "duration": 240, "velocity": 90}}
    ]
  },
  "rendered_change": {"before_sha256": "<64 hex>", "after_sha256": "<64 hex>", "changed": true, "error": ""}
}
```

Rules: `changes` ≤ 64 in MG-498 order, `cut` true when more; counts equal `notes_added/removed/modified`;
`revision_count` = kept rounds up to and including this one; rendering failure → `error` = `orch.critique.render`,
hashes "" and `changed` false. Records stay `aesthetic_judgement: false`. A cancelled round writes no record.

## 2. `ProviderBudgetLedger::verifyUncertain`

```text
Result<VerifyReport> verifyUncertain(std::string_view sessionLabel, const Actor& actor);
```

One write transaction; sends nothing. For each `uncertain` attempt of the session: linked journal receipt committed →
`completed` with the journal usage; linked journal attempt at `intent` → `failed_unsent`; else held. One
`budget.attempt_reconciled` event per change (payload `actor` = `system`, `invoked_by` = who started it). Idempotent.
Errors: `ws.budget.no_session`, `ws.store.read_only`, `ws.store.*`. Attempts in any other state are never touched.
`settle()` keeps refusing settled attempts (`ws.budget.state`).

## 3. Studio CLI `budget verify`

```text
mg studio budget verify --project <dir> --session <label> [--json]
```

Person action (write class `write`, no provider, no network). JSON result:

```json
{"session": "studio", "reconciled": [{"attempt": "pa_…", "to": "completed", "proof": "receipt"}],
 "held": [{"attempt": "pa_…", "reason": "no stored proof; it may have been charged; retry or abandon it", "mock": true}],
 "sent": 0}
```

Exit 0 on success; refusal codes as in §2. Listed in the interface index (regenerated).

## 4. Mute during generation (core guarantee)

A track mute applied through `DocumentBridge::edit` with `exporter::setTrackMute` while a provider send is blocked on
another thread commits in < 100 ms; provider sends never run inside a workspace write transaction.
