# b105 part 1: dispositions of b114 and b113 in design v6.2

Doc-only research note, 2026-12-10 (EST), beside `b105/part-1-design-v6.2.md`. One line per new finding of
`b114-v6.1-redteam.md` (N1-N12), per b114 partial disposition (RT-3, 7, 8, 11, 13, 20) and per text correction of
`b113/st-check-v6.1.md` (ST-1..ST-4). Outcome-blind; nothing built, run, spent or committed; no existing file edited.
Categories as v6.1: **resolved** (text closes it, pending its non-writer PASS in §25), **owner-owed**, **F0b-4-owed**,
**rejected**. "Alt" = a fix other than the reviewer's, with the reason.

## New findings (b114 §A)
| N | Sev | Disposition | Where in v6.2 | Note |
|---|---|---|---|---|
| 1 | major | resolved | §23a (H1/H2), §3.1, §6, §10, §21 item 6, §23, §25 Guards/Writer | Two hashes: H1 (every cell literal: numbers, rules, formulas F1-F7, owner values) before the writer's first input; H2 (F0b values, each with formula id and input receipt hashes) before seal and pilot. N and the Q11 variant rule moved into H1 as literals; N = 4 now only before H1 (narrows V4-2). §25 counts non-literal cells per hash |
| 2 | major | resolved (data F0b-4-owed) | §21 item 1, §16 L-profile, §23a G1 row, §25 Timing | Hashed manifest with past T_cut; all requests of the model id, pooled, no status/lane/arm/brief/outcome filter; only output_tokens and latency_ms; script hash in H1; EL extracts (not a design author), publishes n and p50/p90/p99 only; cap at 3000 = truncated answer; fallback only at n = 0; RT check replaced by script/field/manifest/extractor checks; task-shape mismatch disclosed as L-profile |
| 3 | major | resolved | §9 rows 9-10, 12; §10; §11; §14.1; §23a F1-F4; §25 Guards | F1 deadline = 16 x 3N x (2 x L99 + 5,000) ms; F2 per-request threshold 2 x L99; F3 T_b 24 h; F4 token caps = sums at maximum size (backstops, trip = driver fault, so the ceiling is C only). Computed and logged before the first G1 receipt; never changed after a G1 or pilot result; change = new design. F1-F3 constants are I (research proposal) |
| 4 | major | resolved | §1, §16, §23 V3-3, §25 Guards | t_a on the analysed pairs' cells (all-initiated shares printed alongside); bound stated as realized and conditional on prefix equivalence and D1-D2; one-sided 95% Clopper-Pearson limits printed as information; G3 stays a point rule |
| 5 | major | resolved | §13 (ii), §11 table, §20, §21 item 3, §25 Money | ST-3 wording adopted: no dispatch while any billed check is open; no block start before the previous end check closes PASS; open past T_b = block-level administrative halt; three fixtures |
| 6 | major | resolved | §25, §24, §26 | Every RT, N and ST id in exactly one group (RT-4, 11 into Guards; RT-14 only in Timing; RT-20 in Notes with a one-group-per-id count). Added literal checks: G3 and flag string-equal to H1; F5 recomputation selects the same C_k; truncation, N-exhaustion, backstop, F4, D1 and D2 fixture ids PASS; §13 per-name definition count = 1; Notes term list with counts |
| 7 | minor | resolved | §10, §16 per-arm list and L-N, §25 Arm fairness | N-exhausted attempts and assigned-policy-failure songs per arm; limitation L-N |
| 8 | minor | resolved | §21 item 2, §23a dev row, §25 Arm fairness | K reached without both passes = F0b-2/3 FAIL (no-go); per-arm arm-only vs shared fix counts logged and reported |
| 9 | minor | resolved | §12 | G2/G3 mismatch stated; GO packet prints per-arm pilot terminal-stop shares (custodian, not Q); no rule change |
| 10 | minor | resolved | §14.1 | Band-edge and monotonicity side effects stated; optional slack block declined (logged in H1) |
| 11 | minor | resolved | §21 item 1 | Path rule worded for both arms |
| 12 | minor | owner-owed | §13.1, §23 X row, §23a X row, §25 Timing | Price-knowledge exposure field added for X (yes/no, which facts); value owner-owed with X |

## Partial dispositions of v6.1 (b114 §B)
| RT | Residue (b114) | v6.2 disposition |
|---|---|---|
| 3 | T_b wording left a 40U window | resolved by N5/ST-3 |
| 7 | sample share read as population bound; prefix-equivalence condition dropped | resolved by N4/ST-1/ST-2 |
| 8 | deadline value had no rule and could move after G1 | resolved by N3 (F1, fixed before the first G1 receipt) |
| 11 | hash rule contradicted later-fixed rows; no §25 packet | resolved by N1 (H1/H2) and N6 (Guards); OWED owner cells remain owner-owed and block H1 |
| 13 | selection, filters, fallback, fit, max_tokens open; RT check tautological | resolved by N2; data stay F0b-4-owed |
| 20 | unassigned rows, missing and non-literal checks | resolved by N6 |

## ST text corrections (b113)
| ST | Item | Disposition | Where |
|---|---|---|---|
| 1 | G3 deadline extension needs D1 (no remaining time or allowance in any request or harness rule) and D2 (in-flight-at-deadline booked as deadline) | resolved: b113 corrected §1 text adopted; D3 noted as met by §11; §9 row 3 and §11 deadline row; D1 grep and D2 fixtures in §21 item 3 and §25 Guards | §1, §9, §11, §16, §20, §21, §25 |
| 2 | bound is on realized shares | resolved: "realized" in §1 and §16, CP limits as information | §1, §16 |
| 3 | billed-check gating, else g_max = 2 | resolved (= N5); optional sharpening (class spend <= 20U) adopted | §13, §11, §21 |
| 4 | wording notes: "both arms at p", one-arm 0.325, G1-alone 60%, band 0.47-0.50, floor U = (360,000,000 - X)/200, C grid illustration | all applied | §12, §14, §14.1 |

## Counts
New findings 12: resolved 11 (one with data F0b-4-owed), owner-owed 1 (N12), rejected 0. Partials 6: all resolved in
text (RT-11 keeps its owner-owed cells). ST corrections 4: all applied (2 required, ST-3 doubles N5, 1 optional set).
Still OWED before H1: X and its exposure field, content refusal, K, clustering, onset rule, B2o confirmations (V3-2,
extension, retry), RT-21 floor exposure field. New research constants needing review (I): F1 allowance 5,000 ms and
factor 2, F2 factor 2, F3 T_b 24 h, fallback latency 120,000 ms. Design v6.2 is 460 lines.
