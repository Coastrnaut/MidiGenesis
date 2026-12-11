# B36: listening-packet spec delta for protocol O amendment O8

Draft by a research doc-only agent, 2026-12-10. Engineering hand-off delta only. Research builds nothing and changes
no product code. This file changes `agents-1210b/b5-listening-packet-spec.md` (b5) section by section. b5 stays as
written; where this file and b5 differ, this file wins for the LP1 packet.

**Merged (2026-12-10).** This delta, with the §44 and §50 fixes, is now folded into b5 itself as b5 Revision 2
(sections edited in place, change log at the top of b5). For engineering, b5 Revision 2 is the one spec of record;
this file stays as the record of the delta and its sources.

Change log:

- 2026-12-10 (first draft): O8 delta to b5.
- 2026-12-10 (rulings §50, b43): primary-source fixes. LKFS = LUFS now cited to EBU Tech 3341 / EBU R 128, not
  BS.1770; the -0.691 offset cancels the K-weighting gain at 997 Hz (not 1000 Hz); pure-tone caveat added (tests 16-18
  and 22 are mechanical checks); §10 items 1-5 marked verified with b43 as source, item 6 (fade length) still
  unverified; test 20's 48 kHz pending note cleared (§44's hold lifted by §50); test 16 stated as a 44.1 kHz copy of
  Tech 3341 Table 1 case 1.

Governing text:

- Protocol O amendment O8, end of `docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`. O8 adds six
  listening details and changes no count, pair or draw. O4 stays as written.
- The literature behind O8: `agents-1210b/b25-listening-literature.md` (S3 BS.1770-5, S18 ODAQ, recommendations 1-9).
- Rulings `docs/lab/research-review-audit/rulings-2026-12-10.md` §34 (b5 defaults, O-h seeds), §44 (second seed's
  scope; primary check before the build), §50 (primary check done).
- Primary-source check: `agents-1210b/b43-bs1770-primary-check.md` (BS.1770-5 and -4 official PDFs, EBU Tech 3341 v4,
  libebur128 source and licence).

Marks: **[new]** new code, **[extend]** small change to code on main, **[unverified]** not checked against a
primary source by research (see section 10; after b43 only the fade length remains).

## 1. Map: O8 item to b5 section

| O8 item | b5 sections changed | New behaviour, in one line |
|---|---|---|
| 1. 15 ms fade-in | 4 (Fade), 13 (test 5) | Every excerpt gets a linear 15 ms fade-in at its start, beside the 1 s fade-out. |
| 2. BS.1770 LUFS logged | 5, 7 (key), 10 (counts), 11, 12, 13 | Integrated loudness of every final excerpt is measured and logged; pairs more than 1 LU apart are flagged, never re-matched. RMS matching stays the method. |
| 3. Section at the 30% start | 4, 7 (key), 10, 13 | The key records which section of the song's own section map holds the start bar, for both sides of each pair. |
| 4. Per-trial time stamps; part A halves | 9 (sheet), 10 (counts), 13 | The sheet has a `time_est` column; counts are also given for A01-A10 and A11-A20, descriptively. |
| 5. Pause; "no preference" is valid | 8 (README), 9 (sheet header), 14 (time plan) | A 1-2 minute pause between parts A and B with clock times on the sheet; the README says "none" is a valid answer. |
| 6. Limitation and report table first | 2 (inputs), 10, 11 | Both texts are committed before the session; the tool logs their sha256 and copies the limitation into `counts.json` unchanged. |

## 2. O8 item 1: fade-in (b5 section 4)

Replace b5 section 4's "Fade" bullet with:

- **Fade-in.** Linear fade from 0 over the first `N_in = 662` frames (15 ms at 44100 Hz is 661.5 frames; rounded to
  662). Gain of frame i is `i / 662` for i = 0..661, so frame 0 is exactly 0. Frames from 662 on are unchanged.
- **Fade-out.** As in b5: linear to 0 over the last 44,100 frames (1.000 s); the last frame is 0.
- The two fades never overlap (45 s excerpt). Both apply to every excerpt, including bar-1 starts of short songs
  and padded excerpts, so all items are treated the same.
- **Order of steps** (fixed): cut, fade-in, fade-out, RMS gain with the -1 dBFS peak ceiling, 16-bit encode,
  LUFS measurement (section 3). RMS is measured after both fades, as b5 already measures after the fade-out.
- Key fields (per item): `fade_in_frames` (662), `fade_out_frames` (44100). Key header: `fade_in_ms` (15.0).
- Code [extend]: `blind_listening` gets a fade-in length option. Default 0, so MG-284 output stays byte-identical.
- Excerpt length and WAV size do not change (1,984,500 frames, 7,938,044 bytes).

## 3. O8 item 2: BS.1770 integrated loudness, logged (b5 sections 5, 11, 12)

### 3.1 What changes

- RMS matching to -23.0 dBFS with the -1.0 dBFS peak ceiling **stays the method** (§34 confirmed it; O8 says
  "they are not re-matched"). LUFS is a logged check only.
- After the 16-bit encode, the tool measures the integrated loudness of each excerpt from the written samples
  (decoded as `sample / 32768.0`), so the number is what the listener hears.
- For each part A pair: `lufs_diff_lu = |LUFS(side A) - LUFS(side B)|`. A pair is flagged when `lufs_diff_lu > 1.0`
  (strictly greater). Flagged pairs stay in the analysis and are listed in the report. Nothing is re-rendered or
  re-gained.
- Part B items get the LUFS value too (logged, no flag rule; O8 names pairs only).
- Silent and `no_notes` items: every block falls under the absolute gate, so loudness is undefined. The key writes
  `null` and the flag `lufs_undefined`. A pair with an undefined side is flagged (`lufs_pair_flag = true`,
  `lufs_diff_lu = null`).
- b5 section 5's line "This is RMS matching, not LUFS (BS.1770). That is a stated limitation" is kept and extended:
  "LUFS (BS.1770-5) is logged per excerpt as a check; pairs over 1 LU are listed."

### 3.2 How integrated loudness is computed (ITU-R BS.1770-5, 11/2023, Annex 1)

Source: ITU-R Recommendation BS.1770-5 (11/2023), "Algorithms to measure audio programme loudness and true-peak
audio level", Annex 1 (printed pp. 2-7), `itu.int/rec/R-REC-BS.1770`. **Verified** against the official PDF by b43
(rows 1-13 and 15); Annex 1 is unchanged from BS.1770-4 apart from wording (b43 row 16).

1. **Channels.** Stereo, left and right, weights G_L = G_R = 1.0. FluidSynth renders stereo; the oscillator fallback
   writes stereo too.
2. **K-weighting.** Two cascaded biquads per channel: stage 1 a high-shelf "pre-filter" (head effect), stage 2 a
   high-pass "RLB" filter. Direct form, `y[n] = b0 x[n] + b1 x[n-1] + b2 x[n-2] - a1 y[n-1] - a2 y[n-2]`, state
   starting at 0 at the excerpt's first frame. Double precision.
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
loudness of pure tones. The tone tests of section 8 (16, 17, 18 and the 60 Hz / 2 kHz pair of 22) are therefore
mechanical checks that the code implements the algorithm. They make no claim about what a listener hears; in
particular test 22 shows only that the measure flags that pair, not that a listener hears a 1 LU difference.

### 3.3 Filter coefficients at 44.1 kHz

BS.1770 Annex 1 publishes the two filters' coefficients **for 48 kHz only** (Tables 1 and 2). It does not publish
44.1 kHz values. The 48 kHz digits below are **verified** against Tables 1 and 2 to all printed places (b43 rows 4-6).
ITU's note to both tables: other rates need coefficients that give the same frequency response as the 48 kHz filter;
it gives no method and no other-rate values (b43 row 17).

| Filter | Rate | b0 | b1 | b2 | a1 | a2 |
|---|---|---|---|---|---|---|
| Stage 1 shelf (Table 1) | 48000 | 1.53512485958697 | -2.69169618940638 | 1.19839281085285 | -1.69065929318241 | 0.73248077421585 |
| Stage 2 high-pass (Table 2) | 48000 | 1.0 | -2.0 | 1.0 | -1.99004745483398 | 0.99007225036621 |
| Stage 1 shelf | 44100 | 1.53084123005035 | -2.65097999515473 | 1.16907907992159 | -1.66365511325602 | 0.71259542807323 |
| Stage 2 high-pass | 44100 | 1.0 | -2.0 | 1.0 | -1.98916967362980 | 0.98919903578704 |

Where the 44.1 kHz values come from: they are **derived**, not published. The derivation re-designs both filters at
the target rate from analog prototype parameters by a bilinear transform with frequency pre-warping, the method used
by the open-source libebur128 library (MIT licence; only the published constants are used here, no code copied):

- Shelf: f0 = 1681.974450955533 Hz, gain G = 3.999843853973347 dB, Q = 0.7071752369554196.
  `K = tan(pi f0 / fs)`, `Vh = 10^(G/20)`, `Vb = Vh^0.4996667741545416`, `a0 = 1 + K/Q + K^2`;
  `b = [(Vh + Vb K/Q + K^2)/a0, 2(K^2 - Vh)/a0, (Vh - Vb K/Q + K^2)/a0]`, `a = [1, 2(K^2 - 1)/a0, (1 - K/Q + K^2)/a0]`.
- High-pass: f0 = 38.13547087602444 Hz, Q = 0.5003270373238773. `K = tan(pi f0 / fs)`, `a0 = 1 + K/Q + K^2`;
  `b = [1, -2, 1]`, `a = [1, 2(K^2 - 1)/a0, (1 - K/Q + K^2)/a0]`.

The prototype parameters are libebur128's fit to the 48 kHz table, not text from BS.1770 and not an ITU-given method.
**Verified** as libebur128's published constants against its `ebur128.c` source (licence MIT, `COPYING`, Copyright
2011 Jan Kokemüller) by b43. Scratch re-runs (not committed; research and b43): at fs = 48000 the formula reproduces
Tables 1 and 2 to all 14 printed places; at fs = 44100 it gives the 44.1 kHz rows above; the 44.1 kHz cascade's
magnitude response differs from the ITU 48 kHz filter's by at most 0.0053 dB from 20 Hz to 16 kHz, so it meets ITU's
"same frequency response" rule closely. This is not a conformance claim.

Rule for the code [new]: the tool computes the coefficients from the formula at the render rate (44100) at start-up,
logs them to `build.log` with 17 significant digits, and test 20 (section 8) pins them.

K-weighted gain from these filters (scratch calculation, b43 agrees): at 997 Hz and 48 kHz +0.6910 dB, which is the
-0.691 constant; at 1000 Hz +0.6977 dB (48 kHz) and +0.7005 dB (44.1 kHz). So the 1000 Hz test tone reads about
0.01 LU high (the 1000 Hz vs 997 Hz slope plus the 44.1 kHz design), well inside the ±0.1 LU test tolerance.

### 3.4 Code and fields

- [new] a pure Qt-free function in mg_core (export or analysis), for example `integratedLoudnessBs1770(interleaved,
  frames, channels, rate)`, returning the value (or none), blocks total and blocks kept. It does not change
  `metric_audio.cpp`, whose comment already says its RMS has no K-weighting.
- Key per item: `lufs_integrated` (number rounded to 0.01, or null), `lufs_blocks_total`, `lufs_blocks_kept`,
  flag `lufs_undefined`.
- Key per pair (part A): `lufs_diff_lu` (0.01, or null), `lufs_pair_flag` (bool).
- Key header: `lufs_method` = "ITU-R BS.1770-5 integrated, K-weighting derived at 44100 Hz, abs gate -70 LUFS, rel
  gate -10 LU, 400 ms blocks, 75% overlap, measured on the final 16-bit excerpt", `lufs_flag_threshold_lu` (1.0).
- The key stores LUFS rounded to 0.01 so the cross-platform byte check (b5 test 1) is not upset by last-bit
  differences in `log10`. `build.log` keeps the unrounded value.
- `counts.json`: `lufs_pairs_flagged` (count), `lufs_flagged_pair_items` (list of A items), `lufs_max_pair_diff_lu`.

## 4. O8 item 3: the section where the 30% start lands (b5 sections 4, 7)

- **Source of the map.** The song's own `.mid` file, the same file the tool already parses to render. SMF import
  turns marker meta events (0x06) into `Composition::sections` (MG-830, `src/midi/smf.cpp` around line 590): the
  label is the marker text, the start is the next bar line, the length runs to the next kept marker or the song end,
  and `type` is the label with trailing digits removed (`chorus2` gives `chorus`). MidiGenesis export writes one
  marker per section (`smf.cpp` line 378), so songs from either build carry their map.
- **Lookup.** With start bar index k from b5 section 4 (0-based, the bar of `barToTick(k)`): the section is the one
  with `startBar <= k < startBar + bars`. If several match, the one with the largest `startBar`. Short songs (start
  at bar 1) are looked up the same way.
- **Status values:** `in_section`; `before_first` (the map starts after bar k); `no_sections` (no usable markers).
- **Key per item:** `start_fraction` (S / L, 4 decimals; 0.0 for bar-1 starts), `start_bar` (1-based, already in
  b5), `section_status`, `section_label` (at most 64 bytes UTF-8, cut at a character boundary, flag
  `section_label_truncated`), `section_type`, `section_index` (1-based), `section_count`,
  `section_import_warnings` (count of `import.marker_misaligned` and `import.marker_unused` for that file).
- **Key per pair:** `section_type_match` (true, false, or null when either side is not `in_section`).
- **counts.json:** `section_pairs_known`, `section_same_type_pairs`, `section_status_counts`.
- **No content beyond the process field.** Research does not open any song, excerpt or section text. The tool reads
  the map while rendering and writes only the fields above to the sealed key. The key stays outside the packet and
  unread until the sheet is locked (b5 section 10). At unblinding research reads the `section_*` and
  `start_fraction` fields only for the counts above. The packet folder never holds a section label (test 8 extended).

## 5. O8 item 4: time stamps and part A halves (b5 sections 9, 10)

Sheet v2 replaces b5 section 9's layout:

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

- `time_est`: the clock time when the owner enters that item's answer, `HH:MM:SS` or `HH:MM`, 24 h, Eastern time.
  Blank means missing.
- The sheet is locked by sha256 and cannot be fixed after return, so a bad time does not refuse the sheet. A
  malformed time counts as `time_invalid`; a time earlier than the previous item's counts as a `time_order_break`.
  Choices and ratings keep b5's strict parsing.
- **counts.json:** `time_stamps_present`, `time_stamps_missing`, `time_invalid`, `time_order_breaks`,
  `item_seconds` (per item, the gap from the previous stamp; the first from `session_start_est`; null when either
  end is missing), `pause_minutes` (from the two pause lines, or null).
- **Halves.** `part_a_first_half` and `part_a_second_half`, each with O preferred, F preferred, no preference, not
  rated and side A chosen. Halves follow presentation order: A01-A10 and A11-A20. If part A has n < 20 trials, the
  first half is A01..A(ceil(n/2)). Field `half_split` states the split used. Descriptive only: no test, no p-value.

## 6. O8 item 5: pause and "no preference" (b5 sections 8, 14)

Lines added to README.txt (the file stays about 15 lines and still names no arm, build, lane or count):

- "After part A, stop for 1 to 2 minutes before part B. Write the clock time when the pause starts and when it ends."
- "In part A, `none` means no preference. It is a valid answer. Use it when you have no preference; do not guess."
- "Write the clock time (HH:MM:SS) in `time_est` each time you enter an answer."

Rule: the pause is kept at 1 minute or more even when time runs short; part B is still the part that is cut first.

## 7. O8 item 6: limitation and report table committed first (b5 sections 2, 10, 11)

- `lp-config.json` gains `limitation_text_file` and `report_table_file`. Research commits both to research/paper
  before the session. The limitation text is O8's wording, byte for byte.
- The tool logs both sha256 values in `build.log` and the key header (`limitation_sha256`,
  `report_table_sha256`). Research's pre-listening commit (b5 section 11) adds these two hashes.
- `unblind` re-hashes both files. It refuses on a mismatch (`listen.limitation_changed`) and copies the limitation
  text unchanged into `counts.json` field `limitation`.
- b5 section 10 step 1 gains a check: the commit holding the two texts is earlier than `session_start_est`.
  Research records that check in the "ratings locked" line.

## 8. Acceptance tests (planted fixtures; added to b5 section 13)

All fixtures are synthetic and made by the tests; no paid-run song is used. LUFS tests call the measurement function
on planted buffers, so the renderer is not involved. Expected values marked "scratch" come from research's own
uncommitted calculation and must also hold in the implementation.

- **Test 5 (changed): fades.** As in b5, plus: frame 0 is exactly 0 in both channels; frames 1..661 equal the
  unfaded, gained sample times i/662 within 1 LSB; frames from 662 on equal the unfaded, gained samples within
  1 LSB. A song with a note sounding across S, and a bar-1 short song, both checked.
Tests 16, 17, 18 and the tone pair of test 22 are mechanical checks of the code only (section 3.2 scope note).

- **Test 16, LUFS tone.** 44.1 kHz stereo 1000 Hz sine, -23.0 dBFS peak in each channel, in phase, 20 s:
  -23.0 ± 0.1 LUFS (scratch: -22.99; b43: -22.991). This is a 44.1 kHz copy of EBU Tech 3341 v4 Table 1 case 1
  (§2.9: same signal, same expected value and tolerance), verified by b43. EBU supplies its signals at 48 kHz, so
  test 16 synthesises an analogue, not the EBU file; its expected value rests on the arithmetic (sine mean square,
  two channels, -0.691 offset). Run on float input and again after the 16-bit encode.
- **Test 17, absolute gate.** The same tone 20 s, then 20 s of digital silence: -23.0 ± 0.1 (scratch and b43:
  -23.02; 397 blocks, 200 kept). Same idea as Tech 3341 case 4; different signal.
- **Test 18, relative gate.** The tone 20 s at -23 dBFS, then 20 s at -40 dBFS: -23.0 ± 0.1 (scratch and b43:
  -23.02, 200 of 397 kept). Without the relative gate the value would be about -25.9, so the test catches a missing
  gate. Same idea as Tech 3341 case 3; different signal.
- **Test 19, block count.** A 45 s excerpt gives 447 blocks total.
- **Test 20, coefficients.** At 44100 the computed coefficients equal section 3.3 to 1e-12. At 48000 they equal
  BS.1770-5 Tables 1 and 2 to the printed digits (verified by b43; the earlier pending mark is cleared by rulings
  §50).
- **Test 21, undefined loudness.** A silent excerpt gives `lufs_integrated = null`, `lufs_undefined`, and its pair
  gets `lufs_pair_flag = true`.
- **Test 22, pair flag.** On planted key values: a pair 1.01 LU apart is flagged, 1.00 and 0.99 are not. A planted
  pair with equal RMS and different bass content (a 60 Hz and a 2 kHz tone) has LUFS more than 1 LU apart and is
  flagged, and its `gain_db` equals the RMS-only run (no re-match).
- **Test 23, section at 30%.** Planted .mid, 4/4 at 120 bpm, 100 bars, markers `intro` at bar 1, `verse` at bar 9,
  `chorus2` at bar 25: start bar 31 gives `in_section`, label `chorus2`, type `chorus`, index 3 of 3,
  `start_fraction` 0.3000. No markers gives `no_sections`. One marker at bar 40 only gives `before_first`. A planted
  pair key with types chorus/chorus and verse/chorus gives `section_same_type_pairs` = 1 of 2. A marker label longer
  than 64 bytes is cut and flagged. Test 8's packet scan now also checks that no section label appears in any packet
  file.
- **Test 24, time stamps present.** The blank sheet has the `time_est` column on every item row and the
  `pause_start_est` and `pause_end_est` lines. A planted sheet with all 30 stamps gives present 30, missing 0. One
  with 2 blanks, 1 malformed and 1 out of order gives missing 2, invalid 1, order breaks 1, and is not refused.
  `pause_minutes` is computed from the two pause lines.
- **Test 25, halves.** A planted sheet choosing O in A01-A10 only gives first half O = 10, second half O = 0. An
  18-pair packet splits A01-A09 and A10-A18.
- **Test 26, README.** The README holds the three lines of section 6 byte for byte and still no arm, build or lane
  word.
- **Test 27, limitation.** `counts.json` `limitation` equals the committed file byte for byte. A changed file is
  refused (`listen.limitation_changed`).
- **Test 1 (changed): determinism.** Holds with the new fields; LUFS is compared at its stored 0.01 rounding.

## 9. Revised 60-minute time plan (replaces b5 section 14's table)

| Part | Items | Per item | Minutes |
|---|---|---|---|
| Set-up: open folder, read README, start player | 1 | 5 min | 5.0 |
| A. F vs O blind pairs | 20 | 45 s + 45 s + 20 s rating + 5 s time stamp = 115 s | 38.3 |
| Pause between A and B (O8 item 5) | 1 | 1-2 min, planned 2 | 2.0 |
| B. Garbage screen | 10 | 45 s + 10 s rating + 5 s time stamp = 60 s | 10.0 |
| Buffer: replays, part A short of 20 | | | 4.7 |
| **Total** | | | **60.0** |

- Audio time is unchanged at 37.5 min; the fades do not change length. Rating and stamping time is 10.8 min.
- The buffer falls from 9.1 to 4.7 min. If the session runs long, part B is cut first, as in b5; the pause stays at
  1 minute or more. Fewer than 20 pairs frees buffer; part A is never extended.
- Research's machine time rises only by the LUFS pass (a few seconds for 50 excerpts).

## 10. Primary-source status (updated 2026-12-10 from b43, rulings §50)

Source for items 1-5: `agents-1210b/b43-bs1770-primary-check.md`.

1. The BS.1770-5 algorithm text (steps of section 3.2): **verified** against Annex 1 (b43 rows 1-13, 15). Fixes
   applied: LKFS = LUFS cited to EBU Tech 3341 / R 128; offset at 997 Hz; pure-tone scope note.
2. The 48 kHz coefficient digits in section 3.3: **verified** to all printed places (b43 rows 4-6).
3. The analog prototype parameters and the derivation formula: **verified** as libebur128's published constants and
   method (MIT); not ITU text or an ITU method; consistent with ITU's other-rate rule to 0.0053 dB (20 Hz-16 kHz).
4. Whether BS.1770-5 changed the gating vs earlier editions: **verified unchanged** vs BS.1770-4 (b43 row 16).
5. The EBU Tech 3341 analogy in test 16: **verified** for signal and tolerance (Table 1 case 1); EBU's files are
   48 kHz, so test 16 is a 44.1 kHz copy.
6. The 15 ms fade length comes from O8 and b25's "about 10-20 ms" practice note, not from a tested source.
   **Still unverified** (outside b43's scope).

Source register (b43 drafts; engineering adds them when the listening tool gets its MG id, research takes no S-id):
S883 (BS.1770-5) upgraded to full text; one new entry for libebur128; optionally one claim line added to S540
(Tech 3341 v4).

## 11. b5 open defaults, now confirmed by rulings §34

§34 "listening packet defaults (agents-1210b/b5): confirmed". So b5 section 15 items 1-4 are no longer open:

1. Part B's pool leaves out O comparison and O-min songs.
2. Loudness is matched by RMS (-23 dBFS, -1 dBFS peak ceiling), not LUFS. O8 adds LUFS as a logged check only
   (section 3 here); it does not reopen this default.
3. Short material is padded with silence; the excerpt start is never moved earlier.
4. The renderer is FluidSynth with FluidR3_GM. The oscillator is used only by a dated ruling and only for a whole
   packet.
5. §34 also confirms: no MG-500 A/B alignment and no MG-632 inferential ranking.

One further §34 ruling changes b5 section 3. O-h sets two seeds: the listening draw seed is **20261210** and the A/B
order seed within the listening folder is **20261211**. b5 used one stream. The delta: one `RandomStream` from
20261210 runs the draw (part A steps 1-3, part B steps 1-5). A second stream from 20261211 runs side assignment (part A
step 4), presentation order (part A step 5, part B step 6) and the file codes. Both seeds are logged; `lp-config.json`
gets `draw_seed` and `order_seed` in place of one `seed`. This is research's reading of "A/B order seed within the
listening folder" (default: it covers everything that sets what the folder looks like, not which songs are drawn);
reversible by a dated line before the build.

## 12. Placement

Unchanged from b5 section 12: a Round 8 item by default, built on a Round 8 branch, run from a binary copied out of
its build tree, offline, 0 USD, after the quiet window. The delta adds one pure Qt-free loudness function, one
`blind_listening` option (default off), key and sheet fields, and tests 16-27. No new dependency and no download.
