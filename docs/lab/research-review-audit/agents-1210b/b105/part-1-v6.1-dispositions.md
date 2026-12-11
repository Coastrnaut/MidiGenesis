# b105 part 1: dispositions of the b110 red team in design v6.1

Doc-only research note, 2026-12-10 (EST), beside `b105/part-1-design-v6.1.md`. One line per finding of
`b110-v6-redteam.md` (RT-1..RT-23). Outcome-blind; nothing built, run, spent or committed; no existing file edited.
Categories: **resolved** (text in v6.1 closes the finding, pending its non-writer PASS in §25); **owner-owed** (rule
fixed in v6.1, a value only the owner can give is still missing); **F0b-4-owed** (rule and criterion fixed, the data
come from the F0b-4 receipt); **rejected** (with reason). "Alt" = a fix other than b110's, with the reason.

| RT | Sev | Disposition | Where in v6.1 | Note |
|---|---|---|---|---|
| 1 | blocker | resolved | §13 table (B_ue, w_ue, U), §13 fees bullet, §9 row 13, §20, §21 item 3 | F_r (every per-request, tool, non-token fee) inside B_ue and w_ue; fees enter S at settlement; R release frees only the unspent remainder; billed(r) <= kappa x B_ue(r) now covers fees; rho has no fee term; "no fee" needs a dated receipt plus a planted-fee fixture |
| 2 | major | resolved | §13 kappa row, §13.1 class list, §21 item 3 | kappa = max over every triggerable priced class; named class list; exclusion only by proof (size tier above proven input bound; tier field absent in pinned payload); planted size-tier and fee fixtures |
| 3 | major | resolved | §13 cadence bullet, §21 item 3, §25 Money | per-request usage-field check (k = 1 for unknown classes); billed check after the first pair and at every block end, T_b wait blocks the next block; exposure <= (g - 1) x 20U; g_max = 1 + X/(20U) stated; ST proof stated as conditional; T_b value F0b-owed |
| 4 | major | resolved | §11 table and bullet, §13 containment, §15, §17 | "always fundable to completion"; block-level halts defined; truncated block never resumed or refilled; key refusal provider-side before or inside a block; zero-cost no-send first request = not initiated |
| 5 | major | resolved | §16 primary, §17 | initiated pair = at least one cell initiated; primary on both-initiated pairs; uninitiated member administrative missing in bound tables; counts printed |
| 6 | major | resolved (alt) | §10, §11 table, §20 | N exhausted = answer defect; the per-song request cap equals 16 x 3N, so it cannot bind without a fault: a trip is a driver fault, not a ceiling stop (b110's "ceiling stop" label would hide a driver fault inside G1-G3); two fixtures |
| 7 | major | resolved (alt) | §1, §16 G3 | G3 at t_a > 0.10 or gap > 5 points, so when G3 is silent |d\* - d| <= 0.10 < 0.15 (lower edge of the decision-useful difference); realized bound always printed. Point rule chosen over b110's upper-95% option for checkability at small counts |
| 8 | major | resolved | §1, §11 table, §12 G2(a), §16 G3, §21 item 1 | terminal non-answer = ceiling + deadline in G1, G2(a), G3; provider-side gap > 5 points adds the caveat; per-class counts. Deadline bias bound labelled I (same prefix argument as ceiling) |
| 9 | major | resolved (adjusted) | §12 G2(a) and OC line, §23 V4-1 | G2(a) set to 3+ of 8; OC reported: false no-go at p 0.10 falls 0.339 -> 0.075, power at p 0.25 0.540; joint G1-then-G2(a) GO probabilities shown |
| 10 | major | resolved (alt) | §14.1, §12, §23a | 50,000 micro-USD grid; try the largest C with n_G >= 120, then the largest with n_G >= 100, else no-go; at most two G1 receipts, logged; no Q, dev or pilot input. Largest (not b110's smallest passing) C minimises the d\* bias |
| 11 | major | owner-owed | §23a (column "Fixed by / when", OWED cells), §4, §10, §18, §23, §25 Guards | content refusal, K, clustering, onset marked OWED (B2o, B3o); hash blocked while any OWED or non-literal cell remains (literal check in §25) |
| 12 | major | resolved | §21 item 2, §23a | dev set 8 dev-stream briefs (ids hashed); pass = Q = 1 on >= 2/8 per arm with no instrument failure; only adapter bug fixes with a fixture, mirrored where shared; tuning banned in both arms; both arms iterate together to the same K; last sentence reworded. K value owner-owed (RT-11) |
| 13 | major | F0b-4-owed | §21 item 1 profile rule, §25 Timing | named non-Q source (RC1 usage/latency fields only, extraction logged as M6 exposure; else max_tokens); 16/16/8 paths at p50/p90/p99; numeric RT criterion fixed now; profile data and RT check come with F0b-4 |
| 14 | minor | owner-owed | §13.1, §23, §23a, §25 Money/Timing | X dated before the F0b-4 receipt beside the floor record; both timestamps checked; the number is still owed (B1o) |
| 15 | minor | resolved | §14 RT-15 bullet | floor is a funding condition; truncated core analysed as registered with planned n_G, realized pairs and bounds; no top-up |
| 16 | minor | resolved | §11 headroom bullet | headroom >= mU + kappa x H_unresolved over every pot on the lane |
| 17 | minor | resolved | §10 RT-17 bullet | validation rejection stays inside the attempt; only N exhausted (or a listed terminal defect) is an answer defect |
| 18 | minor | resolved | §16 flag | flag only when both arms < 0.10 or both > 0.90; one-arm extremes reported with the usual interval sentence |
| 19 | minor | resolved | §9 row 11, §10 N4 bullet | "<= 3N per window"; "W recomputed" (grows more than 4/3) |
| 20 | minor | resolved | §25 (all rows) | each pass condition is a literal check: counts, greps, byte-diff = {tool list, GEN sentence}, abs(dstar_ST - dstar_r12) <= 0.005 on the 120 b103 scenarios, timestamps compared with the F0b-4 receipt, ST lemmas re-run by EL against fixture ids |
| 21 | minor | owner-owed | §23 V4-4 row, §25 Timing | field "RC1 cost exposure at 14:58 EST: yes/no, which facts" added; the owner must state it |
| 22 | minor | resolved | §26 glossary and receipt map, §21 item labels | terms defined; receipt map and reviewer roles marked I (R7 table r7.md:30-36 not re-read; double-halt definition I) |
| 23 | minor | resolved | §3.1, §14 (P), §15 | reserve exhaustion: pilot stream filled first, evaluation pool sealed short, sealed count replaces 150; no late writing |

## Counts
Findings 23 (blocker 1, major 12, minor 10). **Resolved 19** (of which 4 with an alternative or adjusted fix: RT-6,
RT-7, RT-10 alt; RT-9 adjusted), **owner-owed 3** (RT-11, RT-14, RT-21), **F0b-4-owed 1** (RT-13), **rejected 0**.
The blocker (RT-1) is resolved in text. Still owed outside these 23: the owner values B1o-B4o (X, content refusal, K,
clustering, onset, principle confirmations, floor exposure field), the F0b values (C via §14.1, kappa class table, T_b,
deadline, latency threshold, profiles) and every §25 PASS. v6.1 is 428 lines.

## Checks for the reviewer of v6.1
- Arithmetic added in v6.1 (V, `python -I`, stdlib binomial): P(>= 2 of 8) and P(>= 3 of 8) at p 0.05/0.10/0.15/0.25 =
  0.057/0.187/0.343/0.633 and 0.006/0.038/0.105/0.321 per arm; either arm = 1 - (1 - x)^2; G1 pass per arm
  P(<= 4 of 40) = 0.952/0.629/0.263/0.016. g_max = 1 + 60,000,000 / 30,000,000 = 3.
- Not verified: whether F0b-1..F0b-5 match R7's table; the double-halt definition; whether RC1 per-request usage and
  latency fields exist in a form engineering can extract without exposing Q.
