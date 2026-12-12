# B5: tooling specification for the owner's 60-minute blind listening packet

Draft by a research doc-only agent, 2026-12-10. Specification and engineering hand-off only. Research builds nothing
and changes no product code. Engineering places the work (Round 8 item or post-experiments sweep).

**Revision 2 (2026-12-10, O8 + §44 + §50). This file is the one spec of record for the LP1 packet.** The O8 delta
(`agents-1210b/b36-listening-spec-o8-delta.md`) and its primary-source fixes are merged here by editing the affected
sections in place; nothing in b36 overrides this file any more. Sections not named below are unchanged from
Revision 1.

Change log:

- Revision 1, 2026-12-10: first spec (rulings §34 confirmed its defaults).
- Revision 2, 2026-12-10: merges b36 (protocol O amendment O8 items 1-6), rulings §34 O-h (two seeds), §44 (second
  seed's scope) and §50 (BS.1770 primary check by b43). Sections changed: 2 (inputs: two seeds, limitation and
  report-table files), 3 (draw and order streams), 4 (fade-in; section at the start bar), 5 (LUFS logged, new
  5.1-5.4), 7 (codes from the order stream; key fields), 8 (README lines), 9 (sheet v2), 10 (limitation check,
  counts, halves), 11 (logs), 12 (code changes), 13 (tests 1, 5 and 8 changed; tests 16-27 added), 14 (time plan),
  15 (open points now confirmed), new 16 (primary-source status).

Governing text:

- `research/paper:docs/lab/research-review-audit/listening-plan-owner-60min-draft.md` (the 60-minute plan).
- Protocol O amendment O4, end of `docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`. O4 replaces
  O3 item 1. O5 item 6 keeps part A as F vs O. Amendment O8 (same file) adds six listening details and changes no
  count, pair or draw.
- Rulings `docs/lab/research-review-audit/rulings-2026-12-10.md` §34 (defaults confirmed; O-h seeds), §44 (second
  seed's scope; primary check before the build), §50 (primary check done).
- Literature: `agents-1210b/b25-listening-literature.md` (S3 BS.1770-5, S18 ODAQ). Primary-source check:
  `agents-1210b/b43-bs1770-primary-check.md`.
- CLAUDE.md: offline default, no network; FluidSynth plus a free GM SoundFont approved by the owner (MG-294 review,
  2026-11-30); no manual DAW steps; Python only in `scripts/experiments/`, kept short; holdout paths never touched.

Status marks used below: **[exists]** means code is on main today; **[extend]** means existing code needs a small
change; **[new]** means new code; **[unverified]** means not checked against a primary source (section 16).

## 1. What already exists (reuse, do not rewrite)

| Piece | Where | What it gives | Use here |
|---|---|---|---|
| FluidSynth backend [exists] | `include/midigenesis/export/fluidsynth.h`, `src/export/fluidsynth.cpp` (MG-294) | `FluidSynthBackend::render` of a whole Composition. Reverb and chorus off, one core, gain 0.6. Name carries the FluidSynth version and the first 12 hex of the SoundFont sha256. | The renderer. |
| FluidSynth loader [exists] | `include/midigenesis/qt/fluidsynth_loader.h`, `src/qt/fluidsynth_loader.cpp` | Loads a user-installed library by absolute path. No search, no download. Qt side (mg_qtsupport). | Host injects it. |
| SoundFont check [exists] | `inspectSoundFont`, `findApproval` in fluidsynth.h | RIFF sfbk check, sha256, approval by sha256 in the user-local manifest. | Refuse an unapproved SoundFont. |
| Approved SoundFont [exists] | `docs/lab/engineering/licenses-review/review-register.md` row 15 | FluidR3_GM.sf2, MIT, 148398306 bytes, sha256 `74594e8f…1bc1cb0`. Rejected alternative: GeneralUser GS. | The SoundFont. |
| Oscillator renderer [exists] | `include/midigenesis/export/audio.h` (`render`, `renderRegion`, `encodeWav16`, `describe`) | Original synth `midigenesis-osc-v1`, exact frame slices, 16-bit WAV writer, RMS and peak. | Fallback only (section 6). WAV writer always. |
| Blind stimulus prep [exists] | `include/midigenesis/analysis/blind_listening.h`, `src/analysis/blind_listening.cpp` (MG-284) | Same renderer for all, fixed length, linear fade-out, RMS matching (default -23 dBFS) with a -1 dBFS peak ceiling, random codes, sealed key, provenance owner-run or synthetic-test. | Loudness and fade logic. It trims from bar 1 only and refuses silence, so it needs [extend]. |
| Owner A/B loop [exists] | `src/cli/listen_cli.cpp`, `include/midigenesis/analysis/preference_loop.h` (MG-632) | `midigenesis listen package|rank`. Side balance (difference at most 1), seeded order, key must lie outside the folder (`pathInsideFolder`), blank `sheet.csv`, provenance line. | Side balance, key-outside check, sheet parsing pattern. Its Bradley-Terry rank is **not** used (O4 forbids inference). |
| Seeded generator [exists] | `include/midigenesis/core/random.h` | `RandomStream`: xoshiro256** seeded through SplitMix64, unbiased `below(n)`. Same output on every platform. | All draws and shuffles. Never `std::shuffle` or `std::uniform_int_distribution` (they differ across standard libraries). |
| Meter and tempo map [exists] | `include/midigenesis/core/time.h` | `barToTick`, `ticksPerBar`, `tickToSeconds`, `secondsToTick`. | Excerpt start bar. |
| Song index format [exists] | `scripts/experiments/run_experiment.py:60` | `songs/index.csv` columns `file,kind,experiment,arm,unit,seed,model,sha256,command`. MIDI lane indexes hold at least path and sha256 (rc1-supplement-block-checks.md K10). | Inputs. |
| A/B instrument alignment [exists, do not use] | `include/midigenesis/export/ab_audition.h` (MG-500) | Copies A's programs onto B. | Not used. Each song keeps its own programs, because instrument choice is part of the output. |

Not present today: an excerpt that starts at a bar line inside the song; a two-part packet (pairs plus singles);
a three-level rating (usable, weak, garbage); a stratified draw; an unblind step bound to a locked sheet hash; a CLI
host that renders through FluidSynth (MG-294's `tests/tools/fluidsynth_tool.cpp` does, but it is a test tool).
`studio export --format wav` is refused today (rc 2, `src/cli/studio_album_export.cpp:794`). `midigenesis render`
uses the oscillator only.

## 2. Inputs

All inputs are named in one packet config file, `lp-config.json`, written by research and committed to
research/paper (its sha256 is logged) before the tool runs.

1. **Pair list `pairs.csv` (part A).** One row per intended F/O brief-seed pair of protocol O (40 rows: 20 briefs x
   seed labels 4 and 5). Columns:
   `pair_id,brief_id,seed_label,f_file,f_sha256,f_rc,o_file,o_sha256,o_rc,complete`.
   - Research fills it from the run logs' per-song lines (rc, committed) and the index files' path and sha256
     columns only. No song content is opened.
   - `complete` is `yes` only when both rc are 0 and both songs were committed.
   - Paths are absolute, under `C:/GIT/MidiGenesis-out/midi/`. F rows point into M3; O rows into the O folders.
2. **Lane index list (part B).** For each lane: a lane name and one or more `index.csv` files.
   Lanes, fixed by the plan: `M` (M batches, frozen build), `T1`, `T1b`, `T2`, `RR`, `O-prod` (O production
   batches). Only the `file` and `sha256` columns are used, and only rows whose file ends in `.mid`.
   Default for research to confirm before the draw: O comparison songs and O-min songs are not in part B, because
   the plan's pool list does not name them. Research may add them as lane `O-cmp` by a dated line before the draw.
3. **Seeds (rulings §34 O-h).** Two unsigned 64-bit integers, written in the rulings file and committed before the
   tool runs: `draw_seed` = **20261210** and `order_seed` = **20261211** (`lp-config.json` fields; there is no single
   `seed` field). Their scope is section 3.
4. **Renderer settings.** FluidSynth library absolute path and its sha256; SoundFont absolute path; the approval
   manifest path. All local. No search and no download.
5. **Limitation and report table (O8 item 6).** `lp-config.json` fields `limitation_text_file` and
   `report_table_file`. Research commits both files to research/paper before the session; the limitation text is
   O8's wording, byte for byte. The tool logs both sha256 values (section 11) and the key header holds them
   (`limitation_sha256`, `report_table_sha256`).

The tool re-checks every input song's sha256 before use and refuses on any mismatch (`listen.input_hash`).
The tool refuses any path that contains `holdout` (case-insensitive) in any input, output or key path
(`listen.forbidden_path`), and never lists a folder it was not given.

## 3. The seeded draw

Two `RandomStream`s (rulings §34 O-h, scope confirmed by §44):

- the **draw stream** from `draw_seed` (20261210) runs only the choice of songs: part A steps 1-3 and part B steps
  1-5;
- the **order stream** from `order_seed` (20261211) runs everything that sets what the folder looks like: side
  assignment (part A step 4), presentation order (part A step 5, part B step 6) and the file codes (section 7).

Draw steps run in this fixed order, so each result is reproducible.

**Part A (20 complete F/O pairs, at most one per brief).**

1. Keep rows with `complete = yes`. Group them by `brief_id`. Sort the groups by `brief_id` (byte order).
2. For each brief with two complete rows, draw one with `below(2)` (rows sorted by seed label). A brief with one
   complete row uses it. A brief with none drops out.
3. If more than 20 briefs remain (cannot happen with 20 briefs, but the rule is fixed), draw 20 by a partial
   Fisher-Yates over the sorted list. If fewer than 20 remain, all are used and the freed time is buffer.
4. Side assignment (order stream): build a list with `floor(n/2)` "O on A" and `ceil(n/2)` "O on B", shuffle it, and assign it to
   the pairs in brief order. O is on side A in `floor(n/2)` or `ceil(n/2)` pairs, never more.
5. Presentation order (order stream): Fisher-Yates shuffle of the n pairs. Trials are numbered A01..A20 in that order.

**Part B (10 excerpts, stratified by lane).**

1. Pool: every `.mid` row of the lane indexes, minus any file whose sha256 equals a song used in part A. Duplicate
   sha256 values across lanes are kept once, under the first lane in the config order, and the duplicate is logged.
2. Lanes present = lanes with at least one pool song. Sort lanes in config order.
3. Stratum step: from each lane present, draw one song (`below(size)` over the lane's rows sorted by path).
4. If more than 10 lanes are present, the stratum step itself is cut to 10 lanes by a seeded draw (cannot happen
   with 6 lanes).
5. Fill step: the remaining 10 minus L slots are drawn uniformly without replacement from the rest of the pool
   (all lanes together, sorted by lane then path).
6. Order (order stream): Fisher-Yates shuffle of the 10. Items are numbered B01..B10.
7. If the pool has fewer than 10 songs, all are used.

The draw is written to the key before any audio is rendered. The draw never looks at song content. Both seeds are
logged.

## 4. Excerpt rule

From the plan: 45 s from the first bar line at or after 30% of the song's length, with a 1 s fade-out. Songs
shorter than 60 s start at bar 1. Both sides of a pair use the same rule. Whole songs are never played.

Exact definitions, fixed before any render:

- **Song length L** = seconds of the end of the last note (the latest note-off), through the song's tempo map.
  This is the same "last note end" rule as MG-500's switch clamp. Trailing silence and the renderer tail are not
  counted.
- **Start bar.** If L < 60.0 s, start tick = `barToTick(0)` (bar 1). Otherwise start tick = the smallest
  `barToTick(k)` with `tickToSeconds(barToTick(k)) >= 0.30 * L`. Start seconds S = `tickToSeconds(start tick)`.
- **Render.** The whole song is rendered once from tick 0 with the renderer tail (1 s). The excerpt is then cut from
  that buffer, so notes that sound across the start are heard as they would be. The buffer is not re-rendered from
  the start bar.
- **Cut.** Frames `[round(S * rate), round(S * rate) + 45 * rate)`. At 44100 Hz that is exactly 1,984,500 frames.
- **Short material.** If the buffer ends before 45 s after S, the rest is filled with digital silence and the pad
  length is recorded in the key (`pad_seconds`). The excerpt is never moved earlier to avoid padding: one rule for
  every song. The pad is never shown in the listening folder.
- **Fade-in (O8 item 1).** Linear fade from 0 over the first `N_in = 662` frames (15 ms at 44100 Hz is 661.5 frames,
  rounded to 662). Gain of frame i is `i / 662` for i = 0..661, so frame 0 is exactly 0. Frames from 662 on are
  unchanged. The 15 ms length is from O8 [unverified, section 16].
- **Fade-out.** Linear fade to 0 over the last 1.000 s (44,100 frames), as in MG-284's fade loop; the last frame is 0.
- The two fades never overlap (45 s excerpt). Both apply to every excerpt, including bar-1 starts of short songs and
  padded excerpts.
- **Order of steps** (fixed): cut, fade-in, fade-out, RMS gain with the -1 dBFS peak ceiling (section 5), 16-bit
  encode, LUFS measurement (section 5.1). RMS is measured after both fades.
- **Section at the start bar (O8 item 3).** The section map comes from the song's own `.mid` file, the file the tool
  already parses to render. SMF import turns marker meta events (0x06) into `Composition::sections` (MG-830,
  `src/midi/smf.cpp` around line 590): the label is the marker text, the start is the next bar line, the length runs
  to the next kept marker or the song end, and `type` is the label with trailing digits removed (`chorus2` gives
  `chorus`). MidiGenesis export writes one marker per section (`smf.cpp` line 378), so songs from either build carry
  their map.
  - Lookup: with start bar index k (0-based, the bar of `barToTick(k)`), the section is the one with
    `startBar <= k < startBar + bars`; if several match, the one with the largest `startBar`. Bar-1 starts are looked
    up the same way.
  - Status values: `in_section`; `before_first` (the map starts after bar k); `no_sections` (no usable markers).
  - The tool reads the map while rendering and writes only the key fields of section 7. Research opens no song,
    excerpt or section text; the key stays outside the packet and unread until the sheet is locked (section 10). At
    unblinding research reads the `section_*` and `start_fraction` fields only for the counts of section 10. The
    packet folder never holds a section label (test 8).

Every excerpt therefore has the same length and the same WAV size (7,938,044 bytes for 16-bit stereo at 44100 Hz).
File size and length carry no cue.

## 5. Rendering and loudness

- **One renderer for the whole packet:** FluidSynth 2.x through `FluidSynthBackend`, SoundFont FluidR3_GM (sha256
  `74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0`), approved by sha256 in the manifest.
- **Fixed settings:** 44100 Hz, stereo, synth gain 0.6, reverb and chorus off, one core (all MG-294 defaults);
  output 16-bit PCM WAV through `audio::encodeWav16`.
- **Programs:** each song keeps its own channels and programs. No MG-500 alignment.
- **Loudness normalisation:** RMS matching over the whole 45 s excerpt to **-23.0 dBFS RMS**, with a **-1.0 dBFS
  peak ceiling** (MG-284's defaults and code). If the ceiling limits the gain, the item is flagged `peak_limited`
  in the key, and the count is reported. This is RMS matching, not LUFS (BS.1770). That is a stated limitation:
  it is what exists, and the renders are inspection audio only. LUFS (BS.1770-5) is logged per excerpt as a check;
  pairs over 1 LU are listed (section 5.1). RMS matching stays the method (§34; O8: "they are not re-matched").
- **Silent excerpts are kept [extend].** MG-284 refuses silence. Here a silent excerpt (RMS at or below
  -119 dBFS) is written as silence, gain 0, flagged `silent` in the key. Silence is a real outcome for the
  garbage screen and must reach the listener. A song with no notes at all is rendered as 45 s of silence and
  flagged `no_notes`.
- **Clipping** after normalisation must be 0 (`describe().clippedSamples`); otherwise the build fails.
- **No render quality claim** is made anywhere in the packet, the key or the report.

### 5.1 BS.1770 integrated loudness, logged only (O8 item 2)

- After the 16-bit encode, the tool measures the integrated loudness of each excerpt from the written samples
  (decoded as `sample / 32768.0`), so the number is what the listener hears.
- For each part A pair: `lufs_diff_lu = |LUFS(side A) - LUFS(side B)|`. A pair is flagged when `lufs_diff_lu > 1.0`
  (strictly greater). Flagged pairs stay in the analysis and are listed in the report. Nothing is re-rendered or
  re-gained.
- Part B items get the LUFS value too (logged, no flag rule; O8 names pairs only).
- Silent and `no_notes` items: every block falls under the absolute gate, so loudness is undefined. The key writes
  `null` and the flag `lufs_undefined`. A pair with an undefined side is flagged (`lufs_pair_flag = true`,
  `lufs_diff_lu = null`).

### 5.2 How integrated loudness is computed (ITU-R BS.1770-5, 11/2023, Annex 1)

Source: ITU-R Recommendation BS.1770-5 (11/2023), "Algorithms to measure audio programme loudness and true-peak
audio level", Annex 1 (printed pp. 2-7), `itu.int/rec/R-REC-BS.1770`. Verified against the official PDF by b43;
Annex 1 is unchanged from BS.1770-4 apart from wording.

1. **Channels.** Stereo, left and right, weights G_L = G_R = 1.0. FluidSynth renders stereo; the oscillator fallback
   writes stereo too.
2. **K-weighting.** Two cascaded biquads per channel: stage 1 a high-shelf filter (head effect), stage 2 a high-pass
   "RLB" filter. Direct form, `y[n] = b0 x[n] + b1 x[n-1] + b2 x[n-2] - a1 y[n-1] - a2 y[n-2]`, state starting at 0 at
   the excerpt's first frame. Double precision.
3. **Blocks.** Gating blocks of 400 ms (17,640 frames at 44.1 kHz) with 75% overlap, so a new block starts every
   100 ms (4,410 frames). Only whole blocks are used. A 45 s excerpt has `floor((1,984,500 - 17,640) / 4,410) + 1 =
   447` blocks.
4. **Block loudness.** `z_c` = mean square of the K-weighted channel c over the block.
   `l_j = -0.691 + 10 log10(G_L z_L + G_R z_R)` LKFS. The -0.691 constant cancels the K-weighting gain at **997 Hz**
   (BS.1770-5 p. 7, Notes 1-2): a 0 dBFS 997 Hz sine on one front channel reads -3.01 LKFS.
5. **Absolute gate.** Keep blocks with `l_j > -70` LKFS (strict).
6. **Relative gate.** Gamma_r = (loudness of the mean of the step-5 blocks' channel-summed energies) - 10 LU. Keep the
   blocks with `l_j > Gamma_r` and `l_j > -70` (both strict).
7. **Integrated loudness.** `L_K = -0.691 + 10 log10(mean over the step-6 blocks of (G_L z_L + G_R z_R))`. Energies
   are averaged, not the dB values. BS.1770 uses only the unit LKFS (1 LKFS step = 1 dB); EBU Tech 3341 (§2.9) and
   EBU R 128 call the same scale LUFS. This spec writes LUFS, citing Tech 3341 / R 128 for the equivalence.

Scope note (BS.1770-5 p. 7, last paragraph): the algorithm is in general not suitable for estimating the subjective
loudness of pure tones. The tone tests of section 13 (16, 17, 18 and the 60 Hz / 2 kHz pair of 22) are therefore
mechanical checks that the code implements the algorithm. They make no claim about what a listener hears; test 22
shows only that the measure flags that pair, not that a listener hears a 1 LU difference.

### 5.3 Filter coefficients at 44.1 kHz

BS.1770 Annex 1 publishes the two filters' coefficients for 48 kHz only (Tables 1 and 2; digits below verified by b43
to all printed places). ITU's note to both tables: other rates need coefficients that give the same frequency
response as the 48 kHz filter; it gives no method and no other-rate values.

| Filter | Rate | b0 | b1 | b2 | a1 | a2 |
|---|---|---|---|---|---|---|
| Stage 1 shelf (Table 1) | 48000 | 1.53512485958697 | -2.69169618940638 | 1.19839281085285 | -1.69065929318241 | 0.73248077421585 |
| Stage 2 high-pass (Table 2) | 48000 | 1.0 | -2.0 | 1.0 | -1.99004745483398 | 0.99007225036621 |
| Stage 1 shelf | 44100 | 1.53084123005035 | -2.65097999515473 | 1.16907907992159 | -1.66365511325602 | 0.71259542807323 |
| Stage 2 high-pass | 44100 | 1.0 | -2.0 | 1.0 | -1.98916967362980 | 0.98919903578704 |

The 44.1 kHz values are **derived**, not published. Both filters are re-designed at the target rate from analog
prototype parameters by a bilinear transform with frequency pre-warping, the method of the open-source libebur128
library (`ebur128.c`; MIT licence, `COPYING`, Copyright 2011 Jan Kokemüller; only the published constants and the
standard formula are used, no code copied):

- Shelf: f0 = 1681.974450955533 Hz, gain G = 3.999843853973347 dB, Q = 0.7071752369554196.
  `K = tan(pi f0 / fs)`, `Vh = 10^(G/20)`, `Vb = Vh^0.4996667741545416`, `a0 = 1 + K/Q + K^2`;
  `b = [(Vh + Vb K/Q + K^2)/a0, 2(K^2 - Vh)/a0, (Vh - Vb K/Q + K^2)/a0]`, `a = [1, 2(K^2 - 1)/a0, (1 - K/Q + K^2)/a0]`.
- High-pass: f0 = 38.13547087602444 Hz, Q = 0.5003270373238773. `K = tan(pi f0 / fs)`, `a0 = 1 + K/Q + K^2`;
  `b = [1, -2, 1]`, `a = [1, 2(K^2 - 1)/a0, (1 - K/Q + K^2)/a0]`.

These constants are libebur128's fit, not ITU text or an ITU method (verified against the library source by b43).
Scratch re-runs (not committed): at fs = 48000 the formula reproduces Tables 1 and 2 to all 14 printed places; at
fs = 44100 it gives the rows above; the 44.1 kHz cascade differs from the ITU 48 kHz response by at most 0.0053 dB
from 20 Hz to 16 kHz. This is consistency with ITU's other-rate rule, not a conformance claim.

Rule for the code [new]: the tool computes the coefficients from the formula at the render rate (44100) at start-up,
logs them to `build.log` with 17 significant digits, and test 20 (section 13) pins them.

K-weighted gain (scratch, b43 agrees): +0.6910 dB at 997 Hz and 48 kHz (the -0.691 constant); at 1000 Hz +0.6977 dB
(48 kHz) and +0.7005 dB (44.1 kHz). So the 1000 Hz test tone reads about 0.01 LU high, well inside the ±0.1 LU test
tolerance.

### 5.4 Code

- [new] a pure Qt-free function in mg_core (export or analysis), for example `integratedLoudnessBs1770(interleaved,
  frames, channels, rate)`, returning the value (or none), blocks total and blocks kept. It does not change
  `metric_audio.cpp`, whose comment already says its RMS has no K-weighting.
- The key stores LUFS rounded to 0.01 so the cross-platform byte check (test 1) is not upset by last-bit differences
  in `log10`. `build.log` keeps the unrounded value. Key fields are in section 7, counts in section 10.

## 6. Renderer fallback

If the FluidSynth library or the approved SoundFont is not available, the tool refuses with
`listen.renderer_unavailable`. It never falls back by itself. Research may then choose the oscillator
(`midigenesis-osc-v1`) for the **whole** packet by a dated line in the rulings file and a `--renderer osc` option.
Mixing renderers within one packet is refused (`listen.mixed_renderer`, same idea as MG-284's
`blind.mixed_instruments`).

## 7. File naming and folder layout

Codes: 6 characters from `23456789ABCDEFGHJKMNPQRSTUVWXYZ` (no 0, O, 1, I, L), drawn from the order stream
(section 3) after side assignment and presentation order, unique within the packet. A code says nothing about lane, arm or build.

Names inside the listening folder:

- Part A: `A07_K4TQ9M_A.wav` and `A07_K4TQ9M_B.wav` (trial, trial code, side).
- Part B: `B03_X8RW2C.wav`.

Layout (two roots on purpose; neither is under `out/`, a run folder, a slot, the gate worktree or the bin-root):

```
C:/GIT/MidiGenesis-listening/LP1/packet/        <- the only folder the owner opens
    README.txt                                  instructions (section 8), no arm or lane words
    sheet.csv                                   blank rating sheet (section 9)
    partA.m3u8                                  A01_A, A01_B, A02_A, ... in order
    partB.m3u8                                  B01 .. B10 in order
    A01_<code>_A.wav ... A20_<code>_B.wav       40 files
    B01_<code>.wav ... B10_<code>.wav           10 files
    packet-manifest.json                        file names, sizes, wav sha256 only
C:/GIT/MidiGenesis-out/listening/LP1/           <- outside the packet; owner is told not to open it
    key.json                                    code -> source path, sha256, arm (F/O), lane, brief, seed label,
                                                start bar, S, L, pad_seconds, gain_db, rms/peak after, flags,
                                                and the Revision 2 fields listed below
    build.log                                   section 11
    staging/                                    renders before copy (deleted after the build; hashes kept in the log)
```

Key fields added in Revision 2:

- **Header:** `draw_seed`, `order_seed`, `fade_in_ms` (15.0), `lufs_method` = "ITU-R BS.1770-5 integrated,
  K-weighting derived at 44100 Hz, abs gate -70 LUFS, rel gate -10 LU, 400 ms blocks, 75% overlap, measured on the
  final 16-bit excerpt", `lufs_flag_threshold_lu` (1.0), `limitation_sha256`, `report_table_sha256`.
- **Per item:** `fade_in_frames` (662), `fade_out_frames` (44100); `lufs_integrated` (rounded to 0.01, or null),
  `lufs_blocks_total`, `lufs_blocks_kept`, flag `lufs_undefined`; `start_fraction` (S / L, 4 decimals; 0.0 for bar-1
  starts), `section_status`, `section_label` (at most 64 bytes UTF-8, cut at a character boundary, flag
  `section_label_truncated`), `section_type`, `section_index` (1-based), `section_count`, `section_import_warnings`
  (count of `import.marker_misaligned` and `import.marker_unused` for that file).
- **Per pair (part A):** `lufs_diff_lu` (0.01, or null), `lufs_pair_flag` (bool), `section_type_match` (true, false,
  or null when either side is not `in_section`).

Rules:

- The key path must not be inside the packet folder (MG-632 `pathInsideFolder` check, `listen.key_inside`).
- Renders go to `staging/` first and are copied into the packet in trial order, then every packet file gets the
  same modification time. Creation order and timestamps carry no cue.
- WAV files carry no LIST/INFO chunk and no source name.
- WAVs are never committed. After unblinding, `key.json`, `build.log` and the filled sheet are committed to the
  private MidiGenesis-out repo. Before listening, only their sha256 values go to research/paper.

## 8. README.txt (listener instructions)

Short, fixed text, about 15 lines. It says: one session, 60 minutes at most; play `partA.m3u8` in any audio player
(no DAW); for each trial listen to A then B once, replays allowed within the buffer; fill `choice` with A, B or
none; then play `partB.m3u8` and fill `rating` with usable, weak or garbage (garbage = unmusical, broken or
silent); a one-line reason is optional; write the start and end time; if time runs short, stop part B and write
the last item reached; do not open any other folder. It names no arm, build, lane or count of each.

It also holds these three lines byte for byte (O8 items 4 and 5; test 26):

- "After part A, stop for 1 to 2 minutes before part B. Write the clock time when the pause starts and when it ends."
- "In part A, `none` means no preference. It is a valid answer. Use it when you have no preference; do not guess."
- "Write the clock time (HH:MM:SS) in `time_est` each time you enter an answer."

## 9. Rating sheet (CSV)

UTF-8, LF, comma separated. Reasons are quoted with `"` and inner quotes doubled.

Sheet v2 (O8 items 4 and 5; replaces v1):

```
# midigenesis owner listening sheet v2
packet_id,lp1-<16 hex>
provenance,
session_start_est,
pause_start_est,
pause_end_est,
session_end_est,
part_b_stopped_after,
part,item,file_a,file_b,choice,rating,time_est,reason
A,A01,A01_K4TQ9M_A.wav,A01_K4TQ9M_B.wav,,,,
...
B,B01,B01_X8RW2C.wav,,,,,
...
```

- `choice` (part A only): `A`, `B` or `none`. Blank = not rated.
- `rating` (part B only): `usable`, `weak` or `garbage`. Blank = not rated.
- `time_est`: the clock time when the owner enters that item's answer, `HH:MM:SS` or `HH:MM`, 24 h, Eastern time.
  Blank means missing. The sheet is locked by sha256 and cannot be fixed after return, so a bad time does not refuse
  the sheet: a malformed time counts as `time_invalid`; a time earlier than the previous item's counts as a
  `time_order_break`. Choices and ratings keep the strict parsing below.
- `pause_start_est`, `pause_end_est`: clock times of the pause between parts A and B.
- `reason`: optional, one line, at most 200 characters.
- `provenance`: `owner-run` when the owner filled it; `synthetic-test` for fixtures (MG-632 rule: synthetic sheets
  never count as owner listening).
- `part_b_stopped_after`: blank, or the last part B item reached when part B is cut. The cut is reported.
- The parser refuses a choice in part B, a rating in part A, unknown values, unknown or duplicate items and a
  missing provenance when any cell is filled (same error style as `pref.loop.sheet`).

## 10. Unblinding and recording

1. The owner returns `sheet.csv`. Research computes its sha256 and commits one dated line to research/paper:
   "ratings locked, sheet sha256 <h>, EST time". Nothing is unblinded before this commit. Research also checks that
   the commit holding the limitation text and report table (section 2 item 5) is earlier than `session_start_est`,
   and records that check in the same line.
2. Research runs `unblind` with `--sheet` and `--locked-sha256 <h>`. The tool refuses if the sheet's sha256 differs
   (`listen.sheet_changed`) or the provenance is not `owner-run` for a report of record. It re-hashes the limitation
   text and report table files and refuses on a mismatch with the key header (`listen.limitation_changed`).
3. The tool joins the sheet with the key and writes, next to the key: `results.csv` (one row per item with arm or
   lane, brief, seed, choice or rating, reason) and `counts.json`.
4. Counts reported (O4 item 5): part A: O preferred, F preferred, no preference, not rated; plus side A chosen (a
   description of position bias). Part B: usable, weak, garbage, not rated, overall and per lane. No sign test, no
   p-value, no interval, no pooling with metrics, never a primary outcome. Label: "one listener's preferences
   (owner), exploratory; garbage screen".
   `counts.json` also holds (Revision 2, all descriptive):
   - `limitation`: the committed limitation text, copied unchanged.
   - LUFS: `lufs_pairs_flagged` (count), `lufs_flagged_pair_items` (list of A items), `lufs_max_pair_diff_lu`.
   - Sections: `section_pairs_known`, `section_same_type_pairs`, `section_status_counts`.
   - Time stamps: `time_stamps_present`, `time_stamps_missing`, `time_invalid`, `time_order_breaks`, `item_seconds`
     (per item, the gap from the previous stamp; the first from `session_start_est`; null when either end is
     missing), `pause_minutes` (from the two pause lines, or null).
   - Halves: `part_a_first_half` and `part_a_second_half`, each with O preferred, F preferred, no preference, not
     rated and side A chosen. Halves follow presentation order: A01-A10 and A11-A20. If part A has n < 20 trials,
     the first half is A01..A(ceil(n/2)). Field `half_split` states the split used. No test, no p-value.
5. Every `garbage` item becomes a process-defect line: lane, build (frozen or v2 sha), batch, brief, seed, song path
   and sha256, flags (`silent`, `no_notes`, `pad_seconds`). It is a follow-up, not a quality estimate.
6. Research commits the counts and the defect lines to the O report. The key, log and sheet go to MidiGenesis-out.

## 11. Logs and hashes

`build.log` (append-only, one key=value line per fact) records:

- Tool binary path and sha256, its commit, and the host (studio ws host or core host).
- Renderer: FluidSynth version string, library sha256, SoundFont sha256, sample rate, gain, reverb/chorus off.
- Loudness target, peak ceiling, excerpt length, fade-in and fade-out, short-song threshold; the LUFS method string
  and the computed K-weighting coefficients at the render rate (17 significant digits).
- Both seeds; sha256 of `lp-config.json`, `pairs.csv`, every lane `index.csv`, the limitation text and the report
  table.
- The draw: per item the source path, its re-checked sha256, lane or arm, brief, seed label.
- Per item: L, start bar, S, pad seconds, gain dB, RMS and peak after, flags, WAV sha256, unrounded LUFS and block
  counts, section status.
- Duplicate pool songs dropped, refusals, and the final packet-manifest sha256 and key sha256.

Before listening, research commits to research/paper only: both seeds, the config sha256, the packet-manifest sha256,
the key sha256, and the limitation and report-table sha256 values. That fixes the packet without revealing it.

## 12. What is C++ and what is a script

**C++ [new/extend] in the Qt-free studio command family (`mg_studio_cli`), two commands:**

- `studio listen packet --config lp-config.json --packet DIR --key-dir DIR [--renderer fluidsynth|osc] --json`
  Draw (section 3), excerpt (4), render and normalise (5), names and layout (7), README and sheet (8, 9), log (11).
  Exit codes follow the studio table: 2 usage, 3 I/O, 5 validation, 7 refused.
- `studio listen unblind --packet-id ID --key-dir DIR --sheet sheet.csv --locked-sha256 H --json`
  Section 10 steps 2-4. Writes only `results.csv` and `counts.json` beside the key.

Renderer seam: `mg_studio_cli` gets a `SynthBackend` from its host, as `studio_host.cpp` already injects the SQLite
store. The `midigenesis_ws` host (links Qt) loads FluidSynth through `qt::FluidSynthLibrary` from the configured
absolute path. The core-only host (`midigenesis_studio_core`) has no FluidSynth and refuses
`listen.renderer_unavailable` unless `--renderer osc` is given. mg_core stays Qt-free.

Code changes, small:

- [extend] `blind_listening`: an excerpt start offset (frames), a pad flag, a keep-silence option and a fade-in
  length option (default 0). Defaults keep MG-284's output byte-identical.
- [new] the pure Qt-free BS.1770 loudness function (section 5.4).
- [new] the section-at-start-bar lookup over `Composition::sections` (section 4).
- [new] a pure `excerptStart(Composition)` helper (L, start bar, S) over `core/time.h`.
- [new] the two-part draw (sections 3.A and 3.B) as a pure function over the two RandomStreams, tested alone.
- [reuse] `pref::pathInsideFolder`, side balance idea from `preference_loop`, `audio::encodeWav16`, `describe`,
  `inspectSoundFont`, `findApproval`.

**C++ [new] in `mg_evidence` (Qt-free, read-only checker):**

- `mg_evidence listening-check --packet DIR --key-dir DIR`: key not inside the packet; no forbidden path; every WAV
  exactly 45 s, 44100 Hz, stereo, 16-bit, equal size; WAV sha256 equals the manifest and the key; no packet file
  name contains a key field; codes unique; part A side balance within 1; part A at most one pair per brief; part B
  covers every lane present (or all lanes when fewer than 10 songs). It renders nothing and writes nothing.
  Research runs it after the build and before handing the folder to the owner.

**Python:** none is needed. Research runs the commands directly. If a wrapper is wanted, it is at most about 30
lines added to the existing `scripts/experiments/evidence.py` (build, check, print hashes), per the "add to an
existing file" rule. Round 8 moves Python to C++, so no new file is proposed.

**Where it runs:** a binary built on a Round 8 branch (or the post-experiments sweep), copied out of its build
tree first. Never the frozen bin-root binary, the reserve build, the freeze worktree, a gate worktree or an active
slot build. It runs offline, sends nothing and costs 0 USD. It runs after the quiet window and never inside it.
Engineering decides placement: a Round 8 item is the default proposal.

## 13. Acceptance tests (planted fixtures, no real songs)

All fixtures are small synthetic MIDI files made by the tests themselves, under the test's temporary folder. No
paid-run song is used in a test. FluidSynth tests use MG-294's fake library (`tests/tools/fake_fluidsynth.cpp`) and
a tiny test SoundFont header, as the existing loader tests do; the oscillator covers the rest.

1. **Determinism.** Two builds from the same config and seeds give byte-identical key, manifest, sheet and WAVs, with
   the Revision 2 fields; LUFS is compared at its stored 0.01 rounding. A different `draw_seed` changes the draw; a
   different `order_seed` changes sides, order and codes but not the songs drawn. Run on Windows, and in CI on Linux and macOS: the draw and key are identical
   across platforms (RandomStream).
2. **Draw rules.** Planted pair list with 20 briefs: 14 with two complete seeds, 4 with one, 2 with none. Expect
   18 pairs, one per brief, the two empty briefs absent, O on side A in 9 pairs. A 25-brief list gives 20. Part B
   planted pool with 6 lanes, one lane of a single song: each lane appears at least once; a song used in part A
   never appears; a pool of 7 songs gives 7 items.
3. **Excerpt start.** Planted songs with known tempo and meter maps:
   - 4/4 at 120 bpm, 100 bars (L = 200 s): 30% = 60 s, start bar 31 (60.0 s exactly; "at or after" includes equal).
   - A tempo change and a 3/4 to 7/8 meter change before 30%: start is the first bar line at or after 0.30 L.
   - L = 59.9 s: start bar 1. L = 60.0 s: the 30% rule.
   - Last note end sets L, not a trailing tempo event or the renderer tail.
4. **Excerpt length exact.** Every WAV has exactly 1,984,500 frames and 7,938,044 bytes, including a song whose
   rest after S is 20 s (pad 25 s recorded in the key, not in the folder).
5. **Fade.** The last 44,100 frames fall linearly to 0; the last frame is 0. Frame 0 is exactly 0 in both channels;
   frames 1..661 equal the unfaded, gained sample times i/662 within 1 LSB; frames from 662 on equal the unfaded,
   gained samples within 1 LSB. A song with a note sounding across S, and a bar-1 short song, both checked.
6. **Loudness.** Non-silent, non-limited items have RMS within 0.05 dB of -23.0 dBFS. A planted loud transient
   triggers `peak_limited` with peak at or below -1.0 dBFS. Clipped samples 0 everywhere.
7. **Silence kept.** A planted song with notes only in its first 10% gives a silent excerpt, flagged `silent`, still
   written. A song with no notes is flagged `no_notes`.
8. **Key never inside the folder.** Key dir equal to, inside, or a case-variant path of the packet folder is
   refused (`listen.key_inside`). The packet folder holds no file whose name or content contains a source path,
   brief id, lane name, arm letter mapping, seed label or section label (scan of every packet text file).
9. **Forbidden paths.** Any input or output path containing `holdout` in any case is refused before any file is
   read.
10. **Hash checks.** A planted input whose sha256 differs from the index is refused (`listen.input_hash`).
11. **Renderer.** Missing library or unapproved SoundFont refuses `listen.renderer_unavailable`; no silent fallback.
    A config that would mix renderers is refused.
12. **No timing cue.** All packet WAVs share one modification time; copy order equals trial order.
13. **Sheet and unblind.** A synthetic-test sheet is parsed and unblinded and is labelled synthetic in
    `counts.json`. A sheet edited after its locked sha256 is refused. Counts equal a hand count on the planted key.
    No p-value or test statistic appears in the output.
14. **Defaults unchanged.** MG-284 and MG-632 existing tests pass unchanged (the [extend] options default off).
15. **Offline.** The commands open no socket (existing offline probe tests cover the studio family).

LUFS tests (16-22) call the measurement function on planted buffers, so the renderer is not involved. Tests 16, 17,
18 and the tone pair of 22 are mechanical checks of the code only (section 5.2 scope note). Expected values marked
"scratch" come from research's own uncommitted calculation (b43 agrees) and must also hold in the implementation.

16. **LUFS tone.** 44.1 kHz stereo 1000 Hz sine, -23.0 dBFS peak in each channel, in phase, 20 s: -23.0 ± 0.1 LUFS
    (scratch: -22.991). This is a 44.1 kHz copy of EBU Tech 3341 v4 Table 1 case 1 (§2.9: same signal, expected value
    and tolerance). EBU supplies its signals at 48 kHz, so the test synthesises an analogue, not the EBU file; its
    expected value rests on the arithmetic (sine mean square, two channels, -0.691 offset). Run on float input and
    again after the 16-bit encode.
17. **Absolute gate.** The same tone 20 s, then 20 s of digital silence: -23.0 ± 0.1 (scratch: -23.02; 397 blocks,
    200 kept). Same idea as Tech 3341 case 4; different signal.
18. **Relative gate.** The tone 20 s at -23 dBFS, then 20 s at -40 dBFS: -23.0 ± 0.1 (scratch: -23.02, 200 of 397
    kept). Without the relative gate the value would be about -25.9, so the test catches a missing gate. Same idea as
    Tech 3341 case 3; different signal.
19. **Block count.** A 45 s excerpt gives 447 blocks total.
20. **Coefficients.** At 44100 the computed coefficients equal section 5.3 to 1e-12. At 48000 they equal BS.1770-5
    Tables 1 and 2 to the printed digits (verified by b43; no longer pending, rulings §50).
21. **Undefined loudness.** A silent excerpt gives `lufs_integrated = null`, `lufs_undefined`, and its pair gets
    `lufs_pair_flag = true`.
22. **Pair flag.** On planted key values: a pair 1.01 LU apart is flagged, 1.00 and 0.99 are not. A planted pair with
    equal RMS and different spectra (a 60 Hz and a 2 kHz tone) has LUFS more than 1 LU apart and is flagged, and its
    `gain_db` equals the RMS-only run (no re-match). This shows only that the measure flags the pair.
23. **Section at 30%.** Planted .mid, 4/4 at 120 bpm, 100 bars, markers `intro` at bar 1, `verse` at bar 9, `chorus2`
    at bar 25: start bar 31 gives `in_section`, label `chorus2`, type `chorus`, index 3 of 3, `start_fraction`
    0.3000. No markers gives `no_sections`. One marker at bar 40 only gives `before_first`. A planted pair key with
    types chorus/chorus and verse/chorus gives `section_same_type_pairs` = 1 of 2. A marker label longer than 64 bytes
    is cut and flagged.
24. **Time stamps.** The blank sheet has the `time_est` column on every item row and the `pause_start_est` and
    `pause_end_est` lines. A planted sheet with all 30 stamps gives present 30, missing 0. One with 2 blanks,
    1 malformed and 1 out of order gives missing 2, invalid 1, order breaks 1, and is not refused. `pause_minutes` is
    computed from the two pause lines.
25. **Halves.** A planted sheet choosing O in A01-A10 only gives first half O = 10, second half O = 0. An 18-pair
    packet splits A01-A09 and A10-A18.
26. **README.** The README holds the three lines of section 8 byte for byte and still no arm, build or lane word.
27. **Limitation.** `counts.json` `limitation` equals the committed file byte for byte. A changed file is refused
    (`listen.limitation_changed`).

Targeted tests per cycle-time rule 2: the new `listen` tests, `^(governance|docs)\.`, and the CLI/studio suites.

## 14. Time plan (fits 60 minutes)

| Part | Items | Per item | Minutes |
|---|---|---|---|
| Set-up: open folder, read README, start player | 1 | 5 min | 5.0 |
| A. F vs O blind pairs | 20 | 45 s + 45 s + 20 s rating + 5 s time stamp = 115 s | 38.3 |
| Pause between A and B (O8 item 5) | 1 | 1-2 min, planned 2 | 2.0 |
| B. Garbage screen | 10 | 45 s + 10 s rating + 5 s time stamp = 60 s | 10.0 |
| Buffer: replays, part A short of 20 | | | 4.7 |
| **Total** | | | **60.0** |

- Audio alone: 40 x 45 s + 10 x 45 s = 37.5 min; the fades do not change length. Rating and stamping time:
  10.8 min.
- If part A has fewer than 20 pairs, the freed time is buffer. Part A is never extended.
- If the session runs long, part B is cut first; the pause stays at 1 minute or more. The owner writes the last item
  reached in `part_b_stopped_after`, and the cut is reported.
- Research prepares everything before the session: build about 10-20 min of machine time (50 whole-song renders of
  about 3 min of audio each, offline), plus a few seconds for the LUFS pass, then `listening-check`, then hashes
  committed. None of this is owner time.

## 15. Former open points, confirmed by rulings §34

No longer open (§34 "listening packet defaults (agents-1210b/b5): confirmed"):

1. Part B pool: O comparison and O-min songs excluded (section 2 item 2).
2. Loudness: RMS -23 dBFS with -1 dBFS peak ceiling (existing code), not LUFS. O8 adds LUFS as a logged check only
   (section 5.1); it does not reopen this default.
3. Short material: pad with silence, never shift the start (section 4).
4. Renderer: FluidSynth with FluidR3_GM; oscillator only by a dated ruling for the whole packet.
5. No MG-500 A/B alignment and no MG-632 inferential ranking.
6. Seeds: draw 20261210, order 20261211 (O-h); the order seed covers sides, order and codes (§44).

## 16. Primary-source status (b43, rulings §50)

Source for items 1-5: `agents-1210b/b43-bs1770-primary-check.md`.

1. BS.1770-5 algorithm steps (section 5.2): verified against Annex 1. LKFS = LUFS is cited to EBU Tech 3341 / R 128,
   not BS.1770; the offset cancels at 997 Hz; pure-tone scope note added.
2. 48 kHz coefficient digits (section 5.3): verified to all printed places.
3. Analog prototype parameters and formula: verified as libebur128's published constants and method (MIT); not ITU
   text; consistent with ITU's other-rate rule to 0.0053 dB (20 Hz-16 kHz).
4. Gating unchanged from BS.1770-4: verified.
5. Test 16 as Tech 3341 Table 1 case 1: verified for signal and tolerance; EBU files are 48 kHz, so test 16 is a
   44.1 kHz copy.
6. The 15 ms fade-in length: from O8 and b25's "about 10-20 ms" practice note, not a tested source. **Still
   unverified.**

Source register: b43 drafts an S883 (BS.1770-5) upgrade to full text and one new libebur128 entry, plus an optional
claim line for S540 (Tech 3341 v4). Engineering adds them when the listening tool gets its MG id; research takes no
S-id.
