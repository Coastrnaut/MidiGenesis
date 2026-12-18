# Data Model: MG-3707

## Gate record (`mg.range_gate/1`, pinned resource, aggregates only)

| Field | Rule |
|---|---|
| schema, profile, version, profile_sha256 | identity; profile_sha256 = manifest sha256 of the profile resource |
| rules | {research_lakh_sha256: 4478ee85…, research_sha256: bc0ba35f…, amendments: [research-lakh amendment 2 (zero eligible), sha256 when published]} |
| inputs | sha256 of each set's variant list and scored table, statistics, screen record, sealed picks, key, pairs |
| sets[] | `funk200` (frame ad54fd92…), `industrial96` (disclosed: reused MG-3683 check titles), `lakh0` (sha256("3707:"+md5) lowest 200) |
| sets[].seeds[].noise_floor | number >= 1e-6 |
| sets[].seeds[].ops[] | {op, class (destructive|velocity|jitter|typicality|identity), eligible, raised, changed_beyond_floor, within_floor, share, rule_pass (true|false|not_applicable), note} |
| sets[].seeds[].c10 | {inside_titles, raised_inside, outside_titles} |
| robustness | `pass` or `fail`; failures[] each {set, seed, op, count, denominator, share} |
| coverage | rotations[0..4] each {terms[] {metric, inside, total, share, overfit_flag}, all_terms {inside, total, share}} |
| agreement | state (pass|fail|pending|not_available); outcome_rule (keep_vs_not|keep_vs_pass); auc {profile, baselines{...}} mean outer-fold with CI; c_index with CI; sensitivity; pairs {decided, agree, no_call, p_value, descriptive}; retest ceiling |
| verdict | `pass` only when robustness and agreement both pass |
| disclosure | "one listener, these renders; outside the human range, not a quality measure" |

Shares are written as decimals with 6 places plus integer counts.

## Guard decision (in-memory)

`TargetDecision {allowed: bool, state: none|fail|pending|sha_mismatch|pass|not_range, message}`; non-range profiles →
`not_range`, allowed.

## Inputs (MidiGenesis-tmp only)

- Scored table (MG-3703): one row per file (originals and variants), metric columns, descriptive columns.
- Variant list (MG-3706).
- Per-rotation bounds (MG-3705) and per-file values with fold (MG-3704).
- Sealed picks, key and pairs (Music, research.md 6).

## State transitions

none → (robustness run) fail | robustness-pass+agreement-pending → (picks sealed) pass | fail. A changed profile resource
returns to none (sha mismatch). A failed profile is never re-gated under changed rules; MG-3706 builds a new version.
