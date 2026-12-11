# b105 part 1: v6.5 dispositions (b140 F1-F20, b141 gaps 1-5, owner literals)
Doc-only research log, 2026-12-10 (EST). Design: `b105/part-1-design-v6.5.md` (from v6.4). Inputs: `b136-h1-literals.md`
(owner 17:50 EST; X exposure restated 18:03 EST), `b140-v6.4-redteam.md`, `b141-h1-registration-draft.md` §14.
Dispositions: **fixed** (rule written as the red team proposed, or a closed gap), **default** (research's reversible
default, RD; owner may restate before H1), **owner** (owner literal applied, or still owed by the owner).
Outcome-blind; arithmetic `python -I` (exact integers, Fraction). No owner literal changed.

| Id | Disposition | Section(s) | Note |
|---|---|---|---|
| OL | owner | 4, 10, 11, 13.1, 13.2, 14, 15, 18, 21, 23, 23a | all b136 literals placed verbatim; X exposure = the 18:03 restatement |
| b140-F1 | default | 11, 13, 13.1, 21 | any X draw = study-level halt; m17 invalidation = study-level halt, no restart at new kappa/U (RD); fixture "block start after X draw refused" |
| b140-F2 | default | 11, 13, 23a F3 | check closes only on a report covering t_last + L_bill with no held request; L_bill = 2 x max lag over 4 V probes rounded up to the bucket (>= 1); T_b 24 h then billing pause; T_pause 168 h then halt; dev pause past T_pause = BLOCKED, not FAIL (RD) |
| b140-F3 | default | 12, 13, 13.3, 21, 23a | V = 5,000,000 inside the pilot pot (20 live requests x 250,000); pilot condition 16U + V <= 40,000,000 (U <= 2,187,500); default edge stays 1,293,103, E_avail 258,620,704, n_G 100, g_max 3.32 (3.90 case unchanged); idle pilot remainder 14,310,352 (was 19,310,352) |
| b140-F4 | fixed | 14.1, 21, 23a | formulas frozen in H1; F1-F3 values before first dev dispatch; F4 input cap, W, grid end on the final binary before first G1 receipt, in H2 |
| b140-F5 | fixed | 13.2, 21, 23a | PASS iff one complete round on one binary hash has >= 2/8 Q = 1 in each arm; halted/incomplete rounds never pass |
| b140-F6 | default | 3.1, 21, 23a | dev-brief writer DW = second isolated session after H1; H1 holds the dev-stream rule; ids/hashes in the dev-set log (H2), hashed before first dev dispatch (RD) |
| b140-F7 | fixed | header, 23, 23a, App. Z | H1 = sha256 of v6.5 lines before "## Appendix Z" at the H1 commit with only ⟨LOCK⟩ fields filled; OWED/option text moved to Appendix Z; 2sU_dev applied; stale 48U removed; exposure field filled for every owner row (RD fill for the rows without a separate owner statement). Residual: legacy L2, L3, L6 need owner literals (see below) |
| b140-F8 | fixed (owner restated 18:03) | 13.1, 23 | X exposure literal now "yes; facts: O 48.68 USD/80 songs, P1 ~1 USD/song"; research's context note kept beside it; owner may restate any row before H1 |
| b140-F9 | default | 11, 23a | outage = status incident or k = 3 consecutive transport/5xx sends (script); cancel only for a non-outcome reason by a person with no Q/per-arm access, logged; Q sealed until the last end record (RD) |
| b140-F10 | fixed | 10, 11, 23a | refusal = pinned API refusal stop_reason only; §11 row; fixtures |
| b140-F11 | default | 11, 18, 23a | 429 row (song, provider-side, G3 (iii)); pre-dispatch pacing on rate-limit headers; F0b pacing receipt or no-go (RD) |
| b140-F12 | default | 1, 11, 12, 16, 21, 23a | F2 latency timeouts counted as terminal non-answers in t_a, G2(a), G1; "G1 does not screen latency" stated (the red team's first option) |
| b140-F13 | fixed | 25 | GM and ZM in Money, with literal checks; every v6.5 id in exactly one group |
| b140-F14 | fixed | 4, 6.1 | onset part of Q5; raw ticks; PPQ = SMF division; F16 table row; harness reports in both arms; velocity-1 intended; fixtures |
| b140-F15 | fixed | 6, 11, 16, 17 | "initiated" the only boundary; m13 reconciler sees no arm or Q, decisions logged |
| b140-F16 | fixed | 12, App. Z | second-pilot sentence deleted |
| b140-F17 | fixed | 21 | manifest = all RC1 request-record files under ⟨LOCK⟩ roots with mtime < T_cut, listed by an H1-hashed script |
| b140-F18 | fixed | 12 | GO mechanical; post-GO abort reported with reason and facts seen |
| b140-F19 | default | 13, 23, 23a | 400 = usage before tax; tax reported separately; owner may restate (then tax enters kappa) (RD) |
| b140-F20 | default | 11, 23a | one study key; after a refusal no block until the owner raises its limit (logged); a key change = new design (RD) |
| b141-1 | fixed | 14 | "120 needs U_dev <= 1,102,941" (= floor(300,000,000/272)) |
| b141-2 | fixed | 11 | content-refusal row in §11 (with F10) |
| b141-3 | fixed | 4, 6.1 | onset rule carried by Q5 (with F14) |
| b141-4 | fixed | 11, 13, 13.2, 23a | 2sU_dev forms with "(= 16U_dev at s = 8)"; no value change |
| b141-5 | default | 23a, 23b | H1 before the F0b-4 price receipt (RD); deviation-log format and order of operations in §23b |

## Research's reversible defaults (RD), for the owner
1. F1: any X draw and any m17 invalidation halt the whole study; no restart rule.
2. F2: L_bill = 2 x largest observed posting lag (4 probes), bucket-rounded; T_b 24 h; T_pause 168 h; past it: block
   halted and study ended (dev: BLOCKED, not FAIL); no probe visible in 72 h = no-go.
3. F3: verification pot V = 5,000,000 micro-USD inside the pilot pot, 20 live requests at <= 250,000 each.
4. F6: dev-brief writer DW = a second isolated session after H1; dev ids/hashes in H2 via the dev-set log.
5. F9: outage = provider status incident or k = 3 consecutive transport/5xx sends; cancel rule; Q sealed to the last end record.
6. F11: 429 = song-level provider-side stop; pacing on rate-limit headers; pacing receipt.
7. F12: F2 timeouts count in t_a, G1 and G2(a).
8. F19: 400 USD = usage before tax.
9. F20: one study key; no block after a refusal until the owner raises that key's limit.
10. b141-5: H1 hashed before the F0b-4 price receipt.
11. F7 exposure fill: rows without a separate owner statement carry research's fill from the 17:50 moment (X facts, b132 text, key totals; direction none stated).
12. Legacy L1: the v4 0 USD Qwen side table is not part of this design.

## Still owed by the owner before H1 (H1 cannot lock without them)
- **B4o legacy literals**: L2 label (research: Exploratory) and the independent statistics reviewer's name; L3 custodian
  and salt holder (research: fresh PM-started session; PM holds the salt); L6 model id rule and effort value (research:
  newest Opus by exact id pinned at freeze; effort per owner, b47 recommended low). Source: `b87-study400-design-v4.md:1016-1024`.
- Optional: restate any RD above or any row's exposure field.
