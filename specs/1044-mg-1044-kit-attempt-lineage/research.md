# Research: MG-1044

R1. Record format. Decision: extend the MG-1043 `attempts.jsonl` lines (one line per status change); the last line of
an attempt is its terminal state; pre-dispatch fidelity fields go in the `started` line. Rationale: one ledger, no
second state machine (F46 risk 1). Alternative: separate fidelity file (rejected: S9-2 says the attempt ledger).

R2. Closed status set. Decision: the funding-note seven plus the kit-run five (`failed`, `timeout`, `child_failed`,
`cancelled`, `incomplete`). Rationale: T2/T4 read the seven names; the others exist in MG-1043; a closed set makes
unknown impossible.

R3. Integrity parse. Decision: re-read MIDI with the core SMF reader and re-serialize canonically; report the reader's
error code on failure. Rationale: R8F32-AC02 asks for SHA and canonical parse. Non-MIDI files: sha256 and size only.

R4. Redaction. Decision: split free text into words, replace words where `secretLike` hits, user home paths
(`C:\Users\<name>`, `/home/<name>`, `/Users/<name>`) and the machine host name with `<redacted>`; cut to 300
characters. Rationale: reuse the command-line rule (MG-737/908); allow-list does the heavy work.

R5. Recovery. Decision: derive the stop point from the presence of `.part`, the renamed artifact, the index row and the
terminal line; append `incomplete` lines; never rename onto an existing name. Rationale: R8F32-AC04; journal pause
hooks give the three kill points.

R6. Replay. Decision: rerun operations through the MG-1043 registry with the recorded seeds; recorded responses are
read from `responses/<attempt_id>.json` via the spy; versions compared before anything runs. Rationale: AC06.

R7. Rules file. Decision: `mg.kit.fidelity_rules/1` lists mechanisms with required fields and named clause checks
(a fixed set of native check functions, one per clause item); the arm map assigns arms to mechanisms and routes; the
P06 constants (empty-table hash, empty-context hash, template hashes) are values in the file. Rationale: S9-13 "rules
are a data file, not code" while the predicates stay native and testable; no expression language (F46 risk 2).

R8. Request hashes. Decision: `first_request_sha256` and `scope_stripped_request_sha256` are inputs written by the
route (MG-1109); this feature checks them (`request_differs`). Rationale: design-gap-routes 4 and 6.

R9. Seed check. Decision: recompute with `mg.kit.order/1` from the plan's master seed and definition seed; compare
`brief_seed` and `arm_order_index`. Rationale: S9-6 (c), FB-011 planted swap.
