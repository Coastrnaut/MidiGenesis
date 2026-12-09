# MIDI for Ableton: engineering-share run plan (exploratory, 2026-12-09)

Owner decisions: 2026-12-07 (lead session) "MIDI for Ableton gets $400. Engineering runs full songs and albums with
the newest Opus, from a copied main build. Every song is kept as a .mid under out/ with a sha256 index"; 2026-12-09
(engineering session) "approved recommended" for this plan and a 2-song pilot; 2026-12-09 (PM session, relayed)
"Yes, as proposed" and, for money left after the pilot, "Decide after pilot". Runs are exploratory (owner 2026-12-09,
via the PM): usable MIDI, not paper evidence. Spend comes only from the engineering share of the key ring.

## Limits

- Engineering share: 400 USD (`real_validation spend-total`, 14:20 EST: 0 spent). The 100 USD reserve and the
  research share are never used. No new approval is needed inside the 400.
- Hard stop: Sat 2026-12-12 23:59 EST (every key-ring dispatch is refused from then on).
- Build: a copy of the frozen MG-769 build (candidate d477a5040), never the gate worktree or an active slot.
- Order: only after the candidate gate passes, the three CIs are green, the freeze is made, and the PM gives its GO.
- Never `fullsong --dry-run` as a no-send probe; the only no-send probe is `--preflight yes`. Never through the
  operator's `op run` (900 s whole-entry bound).
- One key-ring run at a time per machine (`MidiGenesisRealKeyRingRun`, tried without waiting): a second run exits at
  once instead of queueing. Engineering and research paid runs therefore run one at a time, never both at once. The
  PM schedules the lane: research's registered entries go first, and engineering runs only between them, starting a
  song only when no research run holds the lock.

## Command

One song per run, `real_validation aisong` (MG-607: brief, plan, approval, the coordinator with the role tool loop,
final song) on the newest Opus, from the copied build:

    real_validation aisong --share engineering --cap <S+2.40> --timeout 600 --seed N --brief-id <genre>-<n> --brief "<brief text>"
        --out out/midi-for-ableton/<batch>/<id>_s<N> --keep-copy out/midi-for-ableton/<batch>/songs

- Before each batch: `--preflight yes` (no send: caps, hard stop, active key) and `--dry-run yes` (worst-case USD per
  run from the price table; nothing sent). A batch starts only when its worst case fits the share's remainder.
- `--keep-copy` writes every kept song (.mid and its plan .mgl) with index.csv (path, sha256, brief_id, arm,
  engine_seed, model_id, cost_usd, plan sha256) and re-verifies every sha256 (exit 4 on a mismatch).
- Per song, in the batch notes next to index.csv: the frozen build's sha (d477a5040, or the freeze commit), the
  sha256 of the copied real_validation binary (mg_qt_tests.exe, which hosts it), and the exact model id the API
  returned (`model_id_used`), never only "newest Opus".
- TEMP, TMP and every work folder for these runs lie outside every repository (C:/GIT/MidiGenesis-tmp and
  out/midi-for-ableton under it or a folder outside the checkout), as for the research runs.
- Outputs stay under out/ (gitignored). The sha256 index goes to MidiGenesis-out after the runs (OD-R8-2); only the
  paths and hashes are committed here.
- Briefs: original one-sentence texts for the five existing genre fixtures (tests/fixtures/mgl/genres): lofi hip-hop
  (F major, 74 BPM), pop (C major, 112), R&B (Eb major, 80), rock (E major, 120) and trap (C# minor, 140), all 4/4,
  each with a mood and a section shape (for example "a warm, unhurried lofi hip-hop song in F major at 74 BPM with a
  dusty drum loop, a soft Rhodes and a bass that follows the root"). Several seeds per brief. No artist or song names,
  no imitation, no copied material; the holdout is never read.
- Per-request bound: `--timeout 600` (the code's ceiling; the default is 300 s for a non-streamed request of up to
  8192 output tokens). A request that still times out is charged its worst case, recorded as failed and never resent.
- Budget: `--cap` is compared with the share's CUMULATIVE spend (verified 2026-12-09 with a no-send preflight on the
  candidate's binary: research at 59.32 USD spent is refused at `--cap 50` and ready at `--cap 99.32`). So a song's
  cap is `S + 2.40`, where S is the engineering share's spent USD read from `spend-total` right before that song (the
  Round 5 stop line of 2.40 USD per song, as an increment); a song whose worst case does not fit S + 2.40 is refused
  before sending. Its `--dry-run yes` runs with the same `--cap S + 2.40`, so the worst case is checked against the
  2.40 increment. A batch's limit is computed the same way: at most 50 USD of worst case above S read before the batch,
  checked with `--dry-run yes` before the batch starts.

## Steps

1. Pilot, 2 songs (two prompts, seed 1). Expected well under 3 USD in all (Round 5 measured 0.53-0.68 USD per Claude
   AI song). Record the real cost and wall time per song.
2. Size the batches from the pilot: songs = remaining share / (measured cost per song x 1.25 margin), limited by the
   time left in the lane before the hard stop. These are estimates until the pilot measures them.
3. Batches of about 20 songs, with a `spend-total` reading after each batch. Stop rule: stop at 95% of the share, at
   the hard stop, or after 3 failed songs in a row (failures are recorded, never resent: an uncertain request stays
   failed).
4. After the pilot (Thursday morning), report to the PM: the measured cost and wall time per song and how much of the
   400 can realistically be spent by the hard stop. The owner then decides about the rest (lapse or move to
   research).
5. After the runs: verify every index sha256, push the songs and the index to MidiGenesis-out, and record the totals
   (songs kept, failures, USD, hours) in a short result note here.

## Known risks

- Lane time, not money, is the likely limit: at about 5-15 min per song in one lane, 400 USD (several hundred songs)
  does not fit before Sat 23:59 if research also needs the lane. Unspent engineering money lapses when the keys expire,
  unless the owner moves it (an owner decision).
- Albums (owner 2026-12-07 "full songs and albums"; PM 2026-12-09): after the pilot, if the cost per song allows,
  at least one small album batch, a few connected songs with one album bible, through the existing `real_validation
  production` path (the MG-642 S0-S8 stages with an album bible). No new code. Its size goes in the Thursday-morning
  report.
