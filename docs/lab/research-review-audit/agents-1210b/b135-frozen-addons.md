# B135: frozen-ring add-on lines and a second frozen stream (research view, outcome-blind, 2026-12-10 ~18:00 EST)

Owner question (relayed): "how can we make sure the frozen runs use all the funds". Doc-only agent: no run output,
cells.jsonl, song or MidiGenesis-out file was opened. Sources: t1b-protocol.md, rr-replication-protocol.md,
surplus-options/ (README, lead-figures, p3, p4), rulings §56+ (§74-§77, §83-§92, §100-§105). V = stated in those files,
I = inference here. Nothing below is approved; every add-on needs owner words and a deviation item.

## 0. What the frozen ring has, and what its queue spends (I, lead to replace with live figures)

- **Funds (I):** key 3 ~192 at most (key 2 capped at 192.42, V); key 3 ~18 spent at 11:53 (b53, derived), then RR-1a/b
  (~26.5, V 13.26/line), T1b L1-L2, so roughly 100-120 left. Key 5 after O, P5 and P2 01-03: ~191 less batch 03 (~30)
  = ~160 (§100, §101). Frozen ring total ~260-280 (I).
- **Queue left (V caps, I costs):** T1b L3-L6 inside the study room 82.71 (§105: 120 - 37.286260); RR-2..RR-5 planning
  63 (8 + 17 + 21 + 17); P3 4 lines at 13.26 = 53 (cap 60). Total ~170-205.
- **Likely unspent (I): ~60-110 USD.** Add-ons below are sized for 50-150.
- **Time is not binding (I):** the queue ends about Fri 06:00-10:00 at the ring's 13-26 USD/h (lead-figures); about
  36 h remain to the last line start (Sat 22:30, both protocols) minus the quiet window.
- **Share room can bind before key room (I, lead to check):** a line's dry-run W must fit its share's room or the bench
  refuses up front (§74). An RR/P3 line has W 202.61 (lead-figures). Research room ~253 after RR-1 (279.49 - ~26.5) drops
  to ~190 after RR-2..RR-5, so P3 lines may be refused at dry run unless segmented as §74 did for T1b. Engineering room is
  ~258 (400 - 141.39 at L3, §105) against a T1b @12 W of 644.52 (already segmented). Key money that no share can reach
  stays unspent; a share-cap raise is a separate owner decision.

## (a) Ranked add-on lines (value per dollar, judged from design only, never from results)

Unit costs (V, lead-figures and §92): RR/P3 line (30 prompts x 2 arms, 60 cells) 13.26, 0.221/cell, ~60 min. T1b @6
line 11.49 (0.383/cell, 26 min); T1b @12 line 12.19 (30 cells, 0.406 mean, 0.708 max; three segments, ~1 h).
Planning uses x1.25 on these means for the tail (I). §88's study spend (25.09 after L1) suggests L1's billed share
was above 11.49; the lead confirms the per-line figure before sizing.

| Rank | Add-on | Adds (value) | Per cell / per line (planning) | Wall time / line | Needs | Sealed or registered lists |
|---|---|---|---|---|---|---|
| 1 | **T1b-ext medium pairs** (P4 form): one @6 + one @12 line at each new seed, medium, same 30 prompts and commands | +30 medium pairs per block for T1b's paired @12-@6 difference. T1b's non-inferiority margin (-0.05) is under-powered at 60 pairs by design: with a discordant-pair rate of ~0.15 (I), the 90% half-width is ~0.08 at 60 pairs, ~0.058 at 120 and ~0.047 at 180. Highest information per dollar of the four. | 0.38-0.41 per cell; ~24 per block (~30 with margin) | ~1.5 h per block | Owner words: P4 was **not approved** in §85. A protocol amendment to P4 (seeds, sizes, mw5.3 line key extended, since mw5.2/5.3 accept only the six lines), a deviation item | Tuning P001-P030 only (as T1b). New seed labels from a disjoint pre-assigned block (e.g. 41-46), confirmed unused by the lead |
| 2 | **P3 larger: RR-6+ beyond seed 36** (seeds 37, 38, ...) under P3's own text | +30 tools-vs-direct pairs per line beside RR-1. P3 already reads "until the cap stops it"; only the cap (60) and §85's "4 rounds" limit it. The effect is large (T1 +0.317, 0.208-0.420), so the marginal gain is a narrower replication band, not a changed verdict: moderate value. | 0.221 per cell; 13.26 per line (~16.5 with margin). Cheapest per pair (0.44 vs ~0.80) | ~1 h | Owner words raising P3's cap and size; one line added to P3's deviation item. No new protocol text | Tuning P001-P030 (RR's own arms' briefs, allowed by the surplus README). Seeds 37+ confirmed unused |
| 3 | **Balanced RR arm round** (RR-2..RR-5 again at new labels: B @2, C sample 6, D draw 4 (k = 10) at seeds 47-56, C sample 7) | One more balanced sample per arm for the variance sensitivity rows (rr §4). Descriptive only, never in the Holm family. Low-moderate value; it must stay balanced (rr §1 rule), so no single-arm top-up | B ~8, C ~17, D ~21, C ~17: ~63 per round (~79 with margin) | ~4-5 h (C lines are 30 aisong processes) | New dated amendment to rr-replication-protocol (new lines RR-6B..RR-9C), owner words, deviation item | Tuning P001-P030; new labels confirmed unused |
| 4 | **T1b-ext high pairs** (L5/L6 pattern at a new seed) | +30 high pairs for the high replicate, which is not a decision rule (t1b §6). Low value | ~0.5 per cell (I, high effort); ~30-35 per block | ~1.5-2 h | As rank 1 | As rank 1 |

Not proposed: extra seeds on cells that already exist under the same label (the bench skips cells already in
cells.jsonl, b95 point 3; a resend is not allowed); any new brief pool on the frozen ring (no isolated-writer briefs are
needed for the ranks above); the holdout, the RC1 lists or the 400 USD study pool (never).

**Pre-approvable block (research recommendation for the owner's one decision):**

1. Order, fixed now and never changed by results: P3 lines 1-4 as approved; then rank 1 block T1b-ext-1 (seed 41: @6,
   then @12); P3 line 5 (seed 37); T1b-ext-2 (seed 42); P3 line 6 (seed 38); T1b-ext-3 (seed 43); then rank 3; then
   rank 4. The interleave keeps the two cheap lines alternating, so a funds stop never leaves only one kind.
2. **Stop rule:** start the next unit (a T1b-ext *block*, both lines, or one P3 line) only if all hold:
   - frozen-ring key room ≥ 1.5 x the unit's planning cost (T1b-ext block 45, P3 line 25, balanced round 95);
   - the unit's share room ≥ its dry-run W, or the §74 segment rule applies with segments fixed before the first send;
   - the unit's expected wall time x 2 ends before Sat 22:30 EST, after any announced quiet window;
   - no tail alarm GO is outstanding (6.00 per cell, §100).
   Otherwise the block ends and the rest is logged "not run (funds)" or "not run (time)". A T1b-ext @12 line is never
   started without its @6 partner done, and a block cut mid-way keeps only complete pairs (t1b §7).
3. **Reporting:** each add-on labelled "added after the line started" (T1b-ext, RR-6+, RR-arm round 2), beside the
   original, never pooled into T1b's primary or RR-1's replication criterion; one labelled pooled sensitivity row each.
4. **Expected size at ~60-110 surplus (I):** 2-3 T1b-ext blocks plus 1-2 extra P3 lines. The balanced round only fits
   if the surplus is ≥ ~95 after ranks 1-2.
5. **Residual:** a few USD will stay unspent by design (the 1.5x margin). Research does not recommend dropping the
   margin: a cut mid-line costs pairs, not just money.

## (b) A second parallel frozen stream, only as a fallback

**When it would matter:** only if the projected end of the approved queue plus approved add-ons passes Sat 20:30 EST.
On the figures above it does not (I): the ring has ~36 h for ~10-14 h of work.

**Comparability effects:**
- **Same binary, same flags:** possible only if the unchanged 3190b5597 bin-root (re-hashed 46/46) can run a second
  stream with its own ledger and mutex *without a patch*. P1 needed a patch to v2 for its stream (§90); a patch to the
  frozen binary would end its frozen status, so then the option is closed.
- **Keys and rate limits:** two streams on one organisation share provider rate limits. 429s and latency correlate with
  concurrency and can turn into `--timeout 600` or truncation rc 3 cells that the single stream would not produce.
  This is a process difference between lines, not noise. Per-lane keys (§86, 7A) mean the second stream needs its own
  key; key 4 is P1's and is never used.
- **Order and time effects:** T1b pairs compare lines run hours apart. Moving one half of a pair to another stream
  changes the time-of-day and server-drift gap within the pair. Running lines at once shortens the overall time span,
  which reduces model drift across the study (a small gain).
- **Ledger separation:** one writer per ledger (§86.2). The bench skips cells already written in *its own* cells.jsonl,
  so two streams with different out folders could run the same cell twice: the risk is a duplicate, not a skip.
- **Protocol text:** t1b §3 and rr §2 say "one paid run at a time". §86 allowed parallel streams for other lanes only;
  concurrent frozen lines would be a deviation for those lines.

**Acceptable only if all hold:** a separately labelled stream ("frozen-2") with its own ledger, lock, cap file and key;
the unchanged binary; identical commands and flags; whole lines (or whole T1b blocks, both halves together) assigned to
one stream, by a fixed list written before the first send (alternating by position, not chosen by anyone looking at
results); no shared cells and a pre-send check that no cell key appears in both lists; the quiet-window marker
honoured; the stream named in every report row; owner words and a deviation item.

**It must never:** run a cell of a registered line (T1b L3-L6, RR-2..RR-5) concurrently with another frozen line;
split a pair or a line across streams; resend or "complete" a cell the other stream refused; touch key 4, the
optimised ledgers, the holdout or the registered briefs; change any flag to save time; or run during a quiet window.

**Recommendation:** do **not** open a second frozen stream. Keep the single ring, approve the ranked add-on block with
the stop rule, and if a later projection crosses Sat 20:30, cut add-ons from the bottom of the list. Revisit a second
stream only if a *registered* queue line itself would miss Sat 22:30, and then only for add-on lines on the unchanged
binary.
