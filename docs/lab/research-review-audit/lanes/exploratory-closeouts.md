# Exploratory lane closeout reports (RP-207): shells

Written 2026-12-10 ~20:15 EST by a research agent, outcome blind: no run folder, MidiGenesis-out content, cells file,
lane-log result field, ledger CSV or rulings-2026-12-10.md was read; no holdout path was searched or opened. No money,
provider call, build or token. Spec: `specs/rp-207-exploratory-lane-closeout-reports/`.

Template: `docs/lab/research-review-audit/agents-1210b/b134-closeout-templates.md` (commit f9c846471, git-blob sha256
`d2da9809781d0bf5079124764ad14fd16b2231aa942581450cc0c7c88d5bad16`). Each section below copies its b134 section
unchanged (field table, line rules, allowed and forbidden sentences); "§" inside the copied text means a section of
rulings-2026-12-10.md, as in b134, and is cited, not read here.

**Every report in this file is exploratory, not evidence.** Never an RC1 entry, never counted in any study's n, never
pooled across lanes, segments or studies (one labelled O + P2 sensitivity row is the only exception, b134 §2/§5). P1 is
not a closeout here; its fields may be cited only through `p1-scale-reference-fields.md` (steer.md 844e3741f §3).

Fill rule: a section is filled only after the lead's ENDED reference for that lane, only from the lead's process facts,
each value citing its fact (message time EST or lead log path:line); a field the lead cannot give is "unknown (lead:
reason)". Each filled section ends with the wording check line (spec FR-010).

Placeholder count (per `##` section; open shells equal b134, filled sections 0; the 3 counted before the first `##`
heading are the braces of the command itself):

```sh
awk '/^## /{h=$0} {n=gsub(/\{[^}]*\}/,"&"); c[h]+=n} END{for(k in c) print c[k]"\t"k}' docs/lab/research-review-audit/lanes/exploratory-closeouts.md
```

## Protocols (shas at 2026-12-10, research/paper)

| Lane | Protocol | Last commit | git-blob sha256 (prefix) |
|---|---|---|---|
| T1b | `docs/lab/research-review-audit/t1b-protocol.md` | cc00354b1 | d63e947c6dd370d4 |
| RR-1..RR-5 | `docs/lab/research-review-audit/rr-replication-protocol.md` | c255a3fc2 | 262284573a3d2e33 |
| P3 (RR-6+) | `docs/lab/research-review-audit/surplus-options/p3-rr-more-seeds.md` | 56fad1a88 | 199aee86a9228a59 |
| P2 | `docs/lab/research-review-audit/surplus-options/p2-o-extension.md` | 6a58f18c1 | 4865875e49c92614 |
| O | protocol O as b134 §2 names it (febea772...), lead-owned, outside the repository | lead to confirm | lead to confirm |
| P5 | P5 protocol sha as b134 §4 asks; research check `lanes/p5-check.md` | lead to confirm | lead to confirm |

## Common rules (b134 §0, copied)

| Rule | Source |
|---|---|
| Label every lane "exploratory, not evidence"; never an RC1 entry, never counted in any study's n | §80.1, rr §5, t1b title, p1 |
| Spend: billed USD from wire logs is the figure; booked USD is shown beside it, labelled; the cells.jsonl `usd` fallback only as a labelled "not G5" sensitivity | §45 |
| Share-vs-ring gaps are stated "unreconciled, under review", never as zero; zero-token refusals are operational and their bookings corrected in the reconciliation | §62, CLAUDE.md key rules |
| A refusal before any token is rerun as the same cell (attempt 2, own folder); a refusal after answered calls is never resent | §43.7, §87 |
| A 429 is operational and never a resend or a key switch | §92, CLAUDE.md per-lane keys |
| Per line, report the count of truncated role answers as a process field, and add: "includes offline fallback parts where roles were truncated" | §70.3 |
| Per-cell tail alarm (> 6.00 USD) and every PAUSE-marker pause are reported with times; a pause is not a stop | §76(b), §90, §100 |
| Units not reached are "not run (funds)" or "not run (budget)", with the reason; nothing is skipped silently | §74, §87, §89 |
| All times in EST (`TZ=EST5EDT`) | owner rule |
| Never pool across lanes, never compare lanes, except the comparisons named as allowed in a lane's section | §99, §104, p2, p3 |
| No musical metric is read or reported in a closeout; closeouts are process facts only | §80.5, §61 (L47), t1b §8 |

Common forbidden wording (all lanes): "better", "improved", "caused", "reduced failures by", "the model can/cannot",
any quality judgement, any rate pooled over segments or lanes, any figure not traceable to a named log line and sha.


## 1. Frozen ring: RR-1..RR-5, T1b L1-L6, P3 (status: open)

Label: exploratory, not evidence. Template count 48 per instance (one §1a table plus its sentences per line or
segment). Instances to fill, in the §86 line order b134 gives: RR-1 (RR-1a/RR-1b as one line), T1b L1, L3, L4, L5,
L6 (L2 has its own section below), RR-2, RR-3, RR-4, RR-5, P3 (RR-6+). Facts received: none.


Lines in fixed order (§86 map): RR-1a, RR-1b, T1b L1-L6 (segmented), RR-2..RR-5, P3 (seeds 33 onward).
Binary: frozen 3190b5597 bin-root, re-hashed 46/46 before each line (t1b §2). Standing GO per line (§100).

### 1a. Per-line process-fact table (one row per line or segment)

| Field | Value |
|---|---|
| Line / segment id; protocol sha; driver sha; wrapper sha | {line} {protocol_sha} {driver_sha} {wrapper_sha} |
| Binary sha256 and re-hash result | {bin_sha} {rehash n/46} |
| Key used (key 3 / key 5 after release); key-switch events with times | {key} {switch_events or "none"} |
| Start / end EST; pause and resume times (alarm, PAUSE marker, quiet window) | {start} {end} {pauses} |
| Dry-run W; S at line start; C logged; formula used | {W} {S} {C} {formula: §52 RR / §74+§88 T1b / p3} |
| Cells planned / sent / reached the model (input+output tokens > 0) | {planned} {sent} {reached} |
| rc classes: rc 0 count; rc 3 by failure_code class; other rc | {rc0} {rc3: class=count ...} {other} |
| Provider-refused cells (0 output tokens + provider/transport code) | {n_refused} {list} |
| Spend billed / booked; mean per cell; max per cell | {billed} {booked} {mean} {max} |
| Tail alarms (> 6.00); truncated role answers | {n_alarm} {n_trunc} |
| Not-run units and reason | {n} {reason} |

### 1b. Line-specific rules

- **RR-1a / RR-1b** (split by seed 31 then 32): report as one RR-1 line with the split as a process fact (§52).
  Attempt-1 of RR-1a (stopped before send, no spend) is a process fact in its own row (§75). `-segN-copy` folders are
  segments of one cell record, not attempts or samples (§62).
  Allowed: the RR-1 estimate beside T1's, and the pooled T1 + RR-1 estimate (seeds 2, 3, 31, 32) "descriptive only";
  the verdict sentence is exactly "T1 replicated" or "not replicated" per rr §4 criterion. Must say RR-1 is a deliberate
  replication of a seen result (rr §1, §4). Forbidden: any p value, any entry into the registered Holm family (rr §4).
- **RR-2..RR-5:** arm samples only, reported per arm as sensitivity rows beside RC1's own, never replacing them; no
  tests, no p values (rr §4). Disclose dates, post-registration addition, balance rule, drift confounded with sample
  number, one-model/one-effort/one-brief-set scope (rr §4).
- **T1b L1-L6:** segments of a line pool as one line, with the split reported as a process fact (§74). Pairs are
  (prompt, seed, effort) across the @6 and @12 lines (t1b §5). The only verdict sentences are t1b §6's frozen ones:
  "12 supports a default change", "12 still binding", "no gain per USD shown at 12", "12 not cost-effective; 9
  untested", "not supported at high effort", or "not estimable at 12" with the reason (§45.4). High pairs (L5-L6) are a
  replicate, never a decision rule (t1b §5). Provider-refused pairs are excluded and listed, with the sensitivity
  counting them as not accepted (t1b §7). A cut study reports pairs per effort (t1b §7).
- **P3 (RR-6+, seeds 33 onward):** reported as "RR-6+, added after RR started", beside RR-1..RR-5; never pooled into
  RR's registered criterion; a pooled view only as one labelled sensitivity row (p3). Needs its protocol sha and
  deviation item before the first send (§100). A key-3 shortfall in the P3 tail is "not run (funds)" (§89).

Allowed descriptive sentences (frozen ring):
- "{line} ran {sent} cells on key {k} from {start} to {end} EST; {rc0} ended rc 0 and {rc3} rc 3 ({classes})."
- "{line} billed {billed} USD (booked {booked}); mean {mean} and maximum {max} per cell; C was {C}."
- "{n} cells were provider-refused before any token and were rerun as the same cells on key {k} (attempt 2)."
- "Includes offline fallback parts where roles were truncated ({n_trunc} truncated role answers)."
Forbidden: comparing frozen-ring lines with O, P1, P2 or P5; reading T1b or RR spend as frozen-build pricing for the
400 USD study without saying so; any rate pooled across T1b lines other than the t1b §5 pair analysis.

Wording check (FR-010; filled at closeout): date EST: ; checker: ; result: all sentences in b134's allowed list or plain field values / sentences removed: .

## 2. Lane O (status: open)

Label: exploratory, not evidence. Template count 25. Facts received: none.


| Field | Value |
|---|---|
| Protocol, wrapper, driver, test and order-file shas | {febea772...} {o-wrap} {o-run} {o-test} {order 6411c6e3...} |
| Rows planned / sent, per arm (O, O-min) | {80} {sent_O} {sent_Omin} |
| O-min rows skipped "cap priority for O" | {n} (§43.8 as amended §61) |
| rc 0; rc 3 by failure_code class (counts only, no per-arm values until analysis) | {rc0} {class=count ...} (§100, §105) |
| Spend billed / booked against cap 305; mean per row; max per cell | {billed} {booked} {mean} {max} |
| R, N_O, Cmax logs; C per row | {log refs} (§61, §63) |
| Refusals; reruns as -a2; 429s | {n} {n} {n} |
| Key: key 5 only (keys 3-4 never reached) | {key log ref} (§43.3) |
| Start / end EST; ENDED mark; reconciliation line | {start} {end} {ended_ref} (§84.1, §99.5) |
| Contention: the other lane's line logged per row | {log ref} (§64) |
| Truncated role answers | {n} (§70) |

Allowed: O vs O-min within lane O exactly as protocol O's analysis defines (§43; protocol O febea772); the rc 3
rate stated "as a property of O's arm settings" (§100, §105). One labelled pooled sensitivity row O + P2 (§99, §101).
Must state: "exploratory tools-off pilot on development briefs" for O-min (§42/§43.5); contention with frozen lines is a
disclosed limit (§64). Forbidden: comparing O with any frozen-ring line, P1 or P5; reading O's rc 3 classes as a model
property; any flag-change counterfactual ("with higher limits O would...").

Wording check (FR-010; filled at closeout): date EST: ; checker: ; result: all sentences in b134's allowed list or plain field values / sentences removed: .

## 4. P5: five-dollar cost pilot (status: open)

Label: exploratory, not evidence. Template count 10. Facts received: none.


| Field | Value |
|---|---|
| Deviation item; label "P5 cost pilot, exploratory, not evidence"; protocol sha; p5-order.txt LF sha | {..} (§80.1, §99b) |
| Build sha on every row; binary path | {..} (§82.1) |
| Brief list: dev-fixture paths and sha256 | {..} (§80.3, §99b.1) |
| Rows sent per arm (tool-use route / without), fixed order | {n_tools} {n_without} |
| Per row: input, output, cache tokens; booked and billed USD; wall time; request and tool-call counts; retries and repairs; role outcomes; fallback counts | {table} (§80.5) |
| Sub-cap: C = S + min(W, 5.00 - pilot spend); before/after S per row | {..} (§82.1, §99) |
| Total spend vs 5.00; refusal (stops P5, no key switch) | {..} (§80.2) |
| MG-1101 probe: binary path, sha256, copy location, command, spend (<= 0.01), contract-field conformance only | {..} (§82.4, §99b.2) |
| Start / end EST; O ENDED reference before first send; ENDED mark | {..} (§99b.5) |

Allowed: per-song token and cost distributions as pricing input for F0b-4 (C, U, W) only, with the caveat "costs from
the optimised build, not frozen-build costs" (§80.6, §82 caveat). Forbidden: any musical metric; any comparison of the
two arms (cost and process fields shown side by side are not compared or tested, §80.5); pooling with O or any study;
using P5 to tune prompts, tools, ceilings, repair rules or the endpoint (§80.6); any MG-1101 claim beyond field
conformance.

Wording check (FR-010; filled at closeout): date EST: ; checker: ; result: all sentences in b134's allowed list or plain field values / sentences removed: .

## 5. P2: O extension (status: open)

Label: exploratory, not evidence. Template count 9. Facts received: none.


| Field | Value |
|---|---|
| Label "O-ext, added after O started"; deviation item(s); owner words for batch 03 (17:38 EST) | {..} (§99a, §101) |
| Brief files per batch: path, sha256, line count; 5-brief re-read done; no-overlap hash check | {..} (§99, §101, §105) |
| P5 ENDED reference before first send | {..} (§99) |
| Pairs and rows sent per batch (01, 02, 03) and per arm (O, O-min) | {..} |
| rc 0; rc 3 by failure_code class, per batch | {..} |
| Spend billed / booked; line 60.00 + batch 03 booked; C at batch 03 start; mean per row; max per cell | {..} (§101) |
| Refusals; reruns; key: key 5 only, never switched | {..} (§87) |
| Start / end EST per batch; pauses | {..} |
| Truncated role answers | {n} (§70) |

Allowed: P2 reported apart from O; O vs O-min within P2 exactly as protocol O's analysis; the rc 3 rate "as a property
of the arm definitions" (§100); exactly one labelled pooled sensitivity row with O (§99, §101).
Forbidden: pooling P2 into O's primary; more than one pooled row; "F vs O" wording (no F arm, §99a); any comparison with
P1, P5 or frozen lines; reading batch 03 as a separate design (it is the same protocol, §101).

Wording check (FR-010; filled at closeout): date EST: ; checker: ; result: all sentences in b134's allowed list or plain field values / sentences removed: .

## 6. T1b L2 (status: open)

Label: exploratory, not evidence. Template count 16. Facts received: none.


| Field | Value |
|---|---|
| Segments seg1-seg3: P-ranges; boundaries fixed before first send with run-script sha | {P001-P010, ...} {sha} (§74) |
| Wrapper mw5.3 sha; t1bseg sha and test result; blocked-case fix sha | {c14bdabc...} {..} {..} (§76, §77) |
| Per segment: dry-run W, share check, C (with exact study spend to six decimals) | {W} {check} {C} {study_spend} (§88) |
| Per segment: start / end EST, rc, spend; process result file T1b-L2-seg<k>-a<n>-result.json | {..} (§76) |
| Pooled cells.jsonl: rows, distinct cells (must be 30) | {rows} {distinct} (§76, §92) |
| Line total billed / booked; mean per cell; max per cell | {..} (§92) |
| Pause rule: any cell > 6.00 and GO files T1b-GO-L2-seg<k> | {none or list} (§76b) |
| Run-lock blocked events (operational, never not_run) | {..} (§77) |
| Truncated role answers | {n} (§70) |

Allowed: "T1b L2 ran in three segments under §74; the analysis pools them as one line", plus the §1a sentences. L2 is
the @12 partner of L1 for the medium pairs at seed 4 (t1b §3); any pair result appears only in the T1b analysis under
t1b §5-§6, not in this closeout. Forbidden: a per-segment acceptance rate or segment-vs-segment comparison (segments are
one line, §74); any verdict before all six lines or a cut is reported (t1b §6-§7).

Wording check (FR-010; filled at closeout): date EST: ; checker: ; result: all sentences in b134's allowed list or plain field values / sentences removed: .

## Facts received log (all lanes)

| Lane / instance | ENDED reference | Field | Value | Lead citation (time EST or path:line) |
|---|---|---|---|---|
| | | | | |
