# Handoff to engineering: Q11 window outcome (RP-199)

Input files only (no ledger edge). Folder `docs/lab/research-review-audit/agents-1210b/q9-q11/`.

| File | sha256 |
|---|---|
| q11-rule.md | 619e8ea04ce76bb9392a9888ffbf3ad3b3f59b48a22fbdf3ff51ec85587fe615 |
| q11-cases.md | 7124ccb39ed8ff12b93f6aa72182d35f39e9afeccc6022733737159e199b8584 |
| q11-variant-record.md | template, filled at H2 (not hashed) |

## MG-1134 (window outcome AC; F0 sub-check 11)

1. result.json carries, per required window: accepted answer id, accepted response sha256, provider profile, model,
   and the written window/role outcome. The wire log carries, per request: request id, window id, `ok`, response sha256,
   normalised stop reason, usage, `response.truncated`, `context.exhausted` (rule §2).
2. After a §11 terminal stop, the remaining required windows are written as `not_attempted` (rule §7). A pinned
   refusal signal halts with no repair.
3. The independent oracle computes the window outcomes of rule §4 in the order given and the cause classes of §8.
   It writes `q11-wire-linkage-report.json` on the candidate build: per window, accepted answer id, wire request id,
   normalised stop reason, usage, outcome, cause, linkage verdict; plus the schema hash.
4. Zero-send mock fixtures N01-N22 and P01-P10 of q11-cases.md in both arms; every expected value must match.
   N12 (result.json stop rewritten to `end_turn`, wire `max_tokens`) must fail.
5. Route test (rule §10 limit 4): offline or native material can never obtain a wire line or a matching response
   sha256.

## MG-1149 (Q10 checker), variant B only

Under variant B, an answer counts as accepted for Q10 only if its linked wire request is intact (rule §3 step 3, §6).
Notes from other answers are `unattributed`. Expected B effects are in the "B" column of q11-cases.md.

## Design writer (RP-190), keep-note

Place the sha256 of q11-rule.md in the design text before H1, next to §6 [v6.2: N1] and the §26 "Q11 integrity"
glossary entry. RP-199 does not edit the design.
