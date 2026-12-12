# Contract: mg_evidence role-passk (MG-1274)

`mg_evidence role-passk --records FILE --k K [--out REPORT.json] [--json]`

Steps:
1. Usage: missing --records, K not an integer >= 1 -> exit 2 `evidence.usage.argument`.
2. Read FILE (exit 3 `evidence.io.read` when unreadable). Each non-blank line must be a record (data-model.md):
   otherwise exit 7 `role_passk.record_invalid` "line N: <reason>"; a negative count or rejected > proposals -> exit 7
   `role_passk.count_invalid`; a repeated (role, brief, seed, repeat) -> exit 7 `role_passk.duplicate`. No report is
   written on any refusal.
3. Per role: records, proposals, rejected (sums over all records); rejection_rate = rejected/proposals or null.
4. Per task (brief, seed) in the role: n repeats, c successes. n < k -> tasks_excluded += 1. Otherwise pass^k_task =
   C(c,k)/C(n,k), pass@k_task = 1 - C(n-c,k)/C(n,k).
5. pass_k, pass_at_k = means over included tasks (null when none); tasks = included count.
6. Report (data-model.md) written with canonical pretty JSON to --out when given, and returned as the envelope result.
7. Never contacts a provider or the network; provider_calls is always 0.
