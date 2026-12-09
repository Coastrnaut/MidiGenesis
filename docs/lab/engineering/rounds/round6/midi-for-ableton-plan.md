# MIDI for Ableton: engineering-share run plan (exploratory, 2026-12-09)

Owner decisions: 2026-12-07 (lead session) "MIDI for Ableton gets $400. Engineering runs full songs and albums with
the newest Opus, from a copied main build. Every song is kept as a .mid under out/ with a sha256 index"; 2026-12-09
(engineering session) "approved recommended" for this plan and a 2-song pilot. Runs are exploratory (owner 2026-12-09,
via the PM): usable MIDI, not paper evidence. Spend comes only from the engineering share of the key ring.

## Limits

- Engineering share: 400 USD (`real_validation spend-total`, 14:20 EST: 0 spent). The 100 USD reserve and the
  research share are never used. No new approval is needed inside the 400.
- Hard stop: Sat 2026-12-12 23:59 EST (every key-ring dispatch is refused from then on).
- Build: a copy of the frozen MG-769 build (candidate d477a5040), never the gate worktree or an active slot.
- Order: only after the candidate gate passes, the three CIs are green, the freeze is made, and the PM gives its GO.
- One key-ring run at a time per machine (`MidiGenesisRealKeyRingRun`, tried without waiting). Engineering and
  research paid runs share this one lane, so the PM schedules them: research's registered entries go first, and
  engineering fills the gaps.

## Command

One song per run, `real_validation aisong` (MG-607: brief, plan, approval, the coordinator with the role tool loop,
final song) on the newest Opus, from the copied build:

    real_validation aisong --share engineering --seed N --brief-id <tuning prompt id> --hints yes
        --out out/midi-for-ableton/<batch>/<id>_s<N> --keep-copy out/midi-for-ableton/<batch>/songs

- Before each batch: `--preflight yes` (no send: caps, hard stop, active key) and `--dry-run yes` (worst-case USD per
  run from the price table; nothing sent). A batch starts only when its worst case fits the share's remainder.
- `--keep-copy` writes every kept song (.mid and its plan .mgl) with index.csv (path, sha256, brief_id, arm,
  engine_seed, model_id, cost_usd, plan sha256) and re-verifies every sha256 (exit 4 on a mismatch).
- Outputs stay under out/ (gitignored). The sha256 index goes to MidiGenesis-out after the runs (OD-R8-2); only the
  paths and hashes are committed here.
- Briefs: the existing tuning-set prompts (genre and tempo hints), several seeds each. No artist imitation, no copied
  songs; the holdout is never read.

## Steps

1. Pilot, 2 songs (two prompts, seed 1). Expected well under 3 USD in all (Round 5 measured 0.53-0.68 USD per Claude
   AI song). Record the real cost and wall time per song.
2. Size the batches from the pilot: songs = remaining share / (measured cost per song x 1.25 margin), limited by the
   time left in the lane before the hard stop. These are estimates until the pilot measures them.
3. Batches of about 20 songs, with a `spend-total` reading after each batch. Stop rule: stop at 95% of the share, at
   the hard stop, or after 3 failed songs in a row (failures are recorded, never resent: an uncertain request stays
   failed).
4. After the runs: verify every index sha256, push the songs and the index to MidiGenesis-out, and record the totals
   (songs kept, failures, USD, hours) in a short result note here.

## Known risks

- Lane time, not money, is the likely limit: at about 5-15 min per song in one lane, 400 USD (several hundred songs)
  does not fit before Sat 23:59 if research also needs the lane. Unspent engineering money lapses when the keys expire,
  unless the owner moves it (an owner decision).
- Albums: `aisong` makes single songs. Album runs (`production`, the MG-642 S0-S8 stages with an album bible) are a
  second step after the pilot, if lane time allows.
