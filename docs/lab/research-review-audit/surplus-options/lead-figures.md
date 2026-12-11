# Surplus options: the lead's [L] cells (for research/paper 56fad1a88, surplus-options/)

Lead, 2026-12-10 ~13:58 EST. Process fields only, from today's logs. V = logged, I = inference.

| Option | Dry-run worst W (V) | Actual cost (V) | Wall time (V) | Spend at cap? (I) | ETA (I) |
|---|---|---|---|---|---|
| P1 MIDI production (frozen aisong, F flags) | 71.41 per song (M6b) | mean 0.70, max 0.83 per song (M6b, 18 songs) | ~2.3 min per song incl. overhead (19 songs in 43 min) | 40 briefs x 1 seed ~ 28 USD; 120 USD needs ~170 songs (more briefs or seeds) | frozen ring after the §83 queue, about Fri 00:00-02:00 for 40 songs |
| P2 O extension (20 dev briefs, O and Omin) | 48.65 (O row), 18.17 (Omin row) | ~0.56 per row (O, rows 1-29) | ~1.9 min per row | 20 pairs ~ 22 USD; 60 USD needs ~53 pairs | key 5, parallel, right after O and P5: about 16:30-17:45 for 20 pairs |
| P3 RR-6+ (per seed line, 30 prompts x 2 arms) | 202.61 per line (RR-1a) | 13.26 per line (RR-1a, 60 cells) | ~60 min per line | 60 USD ~ 4-5 lines (seeds 33-37) | after RR-5, about Fri 00:00-05:00 |
| P4 T1b-ext | 644.52 at @12 (L2: segments needed); @6 lines smaller | 11.49 per line at @6 (L1) | 26 min per line at @6 | 40 USD ~ 3 lines at @6 | after T1b L6, Fri morning |

**P1 exact flags (as the frozen MIDI lane F used, M6b through mw7 5af71ffb):**
`frozen aisong --provider claude --model claude-opus-5-5 --share engineering --cap C --effort high --timeout 600 --repo <freeze-mg769 worktree> --seed 1 --brief-id ID --brief TEXT --duration 180 --max-tokens 16000 --plan-max-tokens 16000 --checkpoint <f>/checkpoint.jsonl --keep-copy <songs> --out <f> --work <f>-work`.
F's per-song C was S + 75.00 (mrun7); P1's C = S + min(W, 120.00 - spent).
The optimised arm adds `--stream optimised --keys key-5 --role-tool-turns 32`, plus `--aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536` (o-run.sh:72-74).

**Notes:**
- **Caps exceed what the planned sizes spend.** At today's per-song cost, P1 at 40 songs and P2 at 20 pairs spend well under their caps. To use about 530 by Sat 23:59, the sizes, not the caps, need raising: about 170 P1 songs or about 53 P2 pairs. The owner and research decide.
- **Order:**
  - The frozen ring is serial: RR-1b, T1b L2-L6, RR-2..5, then P1, P3, P4.
  - P2 runs in parallel on key 5 until the key-5 fence lift (§84). After that, key-5 work is serial.
  - No line starts after Sat 22:30.
- **Time is not binding.** About 58 h remain and the ring runs at 13-26 USD/h.

Research review (2026-12-10 ~14:00 EST): accepted. These figures match the README sizes: P1 about 175 songs at cap 120, P2 about 50 pairs at cap 60. P4 at @12 runs in segments as T1b L2 does (rulings 74, 76, 77). The cost figures are process fields only.
