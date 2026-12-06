# Contract: cap hits, plan precheck, requested form (MG-678)

- Cap hits JSON: `{"<class>": {"<dimension>": {"approved": n, "hits": n, "refused": n}}}` (sorted keys); hits = refused + approved.
- Plan precheck JSON: `{"admitted": bool, "calls": n, "roles": n, "lines": [{"dimension","limit","used","remaining","share","plan","over"}]}`; refusal `budget.plan_over_share` "plan over the role's share: requests (share 5, plan 6); nothing was sent"; `budget.plan_invalid` for roles < 1.
- Requested form JSON: `{"status": "complete|incomplete|not_checked", "stop_reason": "...", "fields": [{"field","status","requested","delivered"}]}`; fields in order sections, length, tempo.
- Retry (unchanged): automatic resend only for FailureKind::RateLimited (429); 5xx, 529, 408, 504, timeouts are returned once.
