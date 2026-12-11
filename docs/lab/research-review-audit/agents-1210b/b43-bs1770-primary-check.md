# B43: BS.1770-5 primary-text check of b36 §3 (LUFS) and §10

Date: 2026-12-10, about 11:50 EST. Doc-only. No build, binary, token or paid call.

Checked: `agents-1210b/b36-listening-spec-o8-delta.md` §3.2, §3.3, §8 tests 16-20, §10 items 1-5.

## Sources read (cached, gitignored, not committed)

| Cache file (docs/lab/pdf/) | Source | sha256 |
|---|---|---|
| `bs1770-5-202311-itu-r.pdf` (+ `.txt`) | ITU-R BS.1770-5 (11/2023), 32 pages, official PDF `itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf` | `eefb926f72f72a96b96f251067bfee0650a0f29a26f60661d354162038b041ad` |
| `bs1770-4-201510-itu-r.pdf` (+ `.txt`) | ITU-R BS.1770-4 (10/2015), 25 pages, official PDF (`...-201510-S!!PDF-E.pdf`) | `71b8a079500332dcab7ac92133e0c613c5a6868e7b4ecefa651a9e1d32cf7f95` |
| `bs1770-ebu-tech3341.pdf` (+ `.txt`) | EBU Tech 3341 v4 (November 2023), 10 pages, `tech.ebu.ch/docs/tech/tech3341.pdf` | `dd5a7b0b611024e616b86a42c89eed0ded33f3129afc1994204885216fa1619e` |

Also read: libebur128 `ebur128/ebur128.c` and `COPYING` on GitHub (jiixyj/libebur128, master), one fetch each.
`docs/lab/.gitignore` line 3 ignores `/pdf`, so the cache files cannot be added by accident.

Page numbers below are the printed page numbers of BS.1770-5.

## Results

| # | b36 statement | Result | Source |
|---|---|---|---|
| 1 | Four stages: K-weighting, mean square per channel, channel-weighted sum, gating | **verified** | Annex 1 intro, p. 2 |
| 2 | K-weighting is two cascaded stages: stage 1 shelf (head effect), stage 2 high-pass ("RLB") | **verified**. The annex calls stage 1 a shelving filter for a spherical head, stage 2 a high-pass; the cascade is named K-weighting and stage 2 the RLB weighting | p. 3 footnote 1; p. 4 Table 1 title; p. 5; p. 7 |
| 3 | Biquad form `y = b0x0 + b1x1 + b2x2 - a1y1 - a2y2` | **verified** in substance. Fig. 3 is a second-order filter with a0 = 1 implied; tables give b0..b2, a1, a2 | p. 4 Fig. 3, Tables 1-2 |
| 4 | Table 1 (48 kHz): b0 1.53512485958697, b1 -2.69169618940638, b2 1.19839281085285, a1 -1.69065929318241, a2 0.73248077421585 | **verified**, all 14 printed places match | p. 4 Table 1 |
| 5 | Table 2 (48 kHz): b = 1, -2, 1; a1 -1.99004745483398, a2 0.99007225036621 | **verified**, all printed places match | p. 5 Table 2 |
| 6 | Tables are for 48 kHz only | **verified**. Both tables state they are for 48 kHz | p. 4, p. 5 |
| 7 | Channel weights G_L = G_R = 1.0 | **verified** (L, R, C 1.0; surrounds 1.41; LFE excluded) | p. 7 Table 3; p. 2-3 |
| 8 | Block 400 ms, 75% overlap, step 100 ms | **verified**. Tg = 400 ms "to the nearest sample"; overlap 75%; step = 1 - overlap | p. 6, eq. (3) |
| 9 | Only whole blocks; block count `floor((N - Tg)/step) + 1` (447 for 45 s at 44.1 kHz) | **verified**. Incomplete blocks at the end are not used; j runs 0..(T - Tg)/(Tg·step). 17,640 frames per block and 4,410 per step are exact at 44.1 kHz | p. 6, eq. (3) |
| 10 | Block loudness `l_j = -0.691 + 10 log10(sum G_i z_ij)` | **verified** | p. 6, eq. (4) |
| 11 | Absolute gate: keep `l_j > -70` LKFS (strict) | **verified**, strict `>` | p. 6, eq. (6) |
| 12 | Relative gate: loudness of the mean energy of absolute-gated blocks, minus 10; keep `l_j > Gamma_r` | **verified**. Gamma_r is computed from blocks above Gamma_a; the final set is `l_j > Gamma_r and l_j > Gamma_a`, strict | p. 6 eq. after (5); p. 7 eq. (7) |
| 13 | Integrated loudness averages energies, not dB | **verified**. Eq. (5) writes `sum_i G_i · (1/|Jg|) sum_j z_ij`; this equals b36's mean over blocks of `sum_i G_i z_ij` (linear sums swap) | p. 6 eq. (5); p. 7 |
| 14 | LKFS and LUFS the same unit | **not found in BS.1770-5**. BS.1770 uses only LKFS; it defines 1 LKFS step = 1 dB. EBU Tech 3341 uses LUFS for the same scale. b36's statement is true by convention, but cite Tech 3341 / EBU R 128, not BS.1770 | p. 7; Tech 3341 §2.9 |
| 15 | -0.691 offset | **verified**, with one detail. The constant cancels the K-weighting gain at **997 Hz**, not 1000 Hz. A 0 dBFS 997 Hz sine on one front channel reads -3.01 LKFS | p. 7, Notes 1-2 |
| 16 | BS.1770-5 did not change gating vs -4 | **verified**. A word-by-word diff of Annex 1 (-4 vs -5, scratch, figures dropped) shows only wording and typesetting changes ("2-stage" to "two-stage", "Appendix" to "Attachment", a footnote moved, `jstep1` typo fixed to `jstep+1`). Thresholds, block length, overlap, coefficients, weights and formulas are identical. What -5 adds is Annex 4 (object-based audio) and recommends 3 | -5 recommends 1-5 and Annex 4; -4 Annex 1 |
| 17 | Other sample rates: ITU gives no coefficients | **verified, and ITU does say something**. Both tables carry the same note: other rates need different coefficients, chosen to give the same frequency response as the 48 kHz filter; coefficients may be quantized; tests showed the algorithm is not sensitive to small coefficient changes. ITU gives no method and no other-rate values | p. 4 below Table 1; p. 5 above Table 2 |

Extra notes from the primary text that b36 does not mention:

- BS.1770-5 says the algorithm is in general **not suitable to estimate the subjective loudness of pure tones**
  (p. 7, last paragraph). b36's tone tests (16-18, 22) are mechanical checks of the code, so this does not break
  them. But test 22's 60 Hz vs 2 kHz pair shows only that the measure flags it, not that a listener hears 1 LU.
  Suggest one sentence saying so in b36 §8 or §10.
- BS.1770-5 Note 2 to the recommends points to **Report ITU-R BS.2217** for compliance test material (p. 2). Not read
  here. It is the ITU-side test set; Tech 3341 is the EBU supplement.

## 44.1 kHz derivation (b36 §3.3, §10 item 3)

- **It is not ITU text.** BS.1770-5 gives only the 48 kHz tables and the "same frequency response" rule (row 17).
  The analog-prototype re-design is libebur128's method.
- **libebur128 constants verified against its source.** `ebur128.c` (filter init) uses f0 1681.974450955533,
  G 3.999843853973347, Q 0.7071752369554196 and Vb exponent 0.4996667741545416 for the shelf, and f0
  38.13547087602444, Q 0.5003270373238773 for the high-pass, with `K = tan(pi f0 / samplerate)` at the stream's own
  rate. All match b36 to every digit. Licence: `COPYING` is MIT (Copyright 2011 Jan Kokemüller). The file header
  names no licence itself; it points to COPYING.
- **Scratch re-run (not committed).** At 48 kHz the formula reproduces Table 1 and Table 2 to all 14 printed places.
  At 44.1 kHz it gives exactly b36's 44.1 kHz rows (14 places). The 44.1 kHz cascade's magnitude response differs
  from the ITU 48 kHz table's by at most 0.0053 dB from 20 Hz to 16 kHz. So the derivation meets ITU's
  "same frequency response" rule closely in the audible band.
- K-weighted gain at 1 kHz: +0.6977 dB at 48 kHz, +0.7005 dB at 44.1 kHz (matches b36). At 997 Hz and 48 kHz the
  gain is +0.6910 dB, which is the -0.691 constant (row 15).
- Status for b36: item 3 of §10 becomes "verified as libebur128's published constants and method; consistent with
  ITU's other-rate rule to 0.0053 dB; not an ITU-given method". Test 20's 48 kHz part can be un-pended.

## EBU Tech 3341 and test 16 (b36 §10 item 5)

- **Verified.** Tech 3341 v4 Table 1, test case 1 (§2.9, printed p. 8): stereo 1000 Hz sine, -23.0 dBFS peak per
  channel, in phase on both channels, 20 s; expected M, S, I = -23.0 ± 0.1 LUFS. b36 test 16 matches this signal and
  tolerance.
- **One difference.** Tech 3341's minimum-requirement signals are supplied at **48 kHz** (§2.9, after Table 1). b36's
  test 16 synthesises the same signal at 44.1 kHz. So test 16 is an analogue of case 1, not the EBU file. b36 already
  says its expected value rests on arithmetic; that stays right. Scratch value at 44.1 kHz: -22.991 LUFS (b36:
  -22.99).
- Tech 3341 also notes that 1 kHz lies on a filter slope, so frequency and filter errors move the reading
  (§2.9 note). This supports b36's ±0.1 tolerance and the 0.01 LU 44.1 kHz offset being small.
- Related cases worth naming in b36 (optional): test 17 (tone then silence) mirrors the absolute-gate idea of Tech
  3341 case 4 (blocks at -72 dBFS dropped); test 18 (tone then -40 dBFS) mirrors the relative-gate idea of case 3
  (-36 dBFS parts dropped). b36's own signals differ from both. Scratch arithmetic for tests 17 and 18 agrees with
  b36: 397 blocks, 200 kept, about -23.02 LUFS; without the relative gate test 18 reads about -25.9.
- Tech 3341 v2 changed the EBU relative gate from -8 to -10 LU (document history). BS.1770-4 and -5 both use -10;
  so -10 is right for the current texts.

## §10 status after this check

| b36 §10 item | Status now |
|---|---|
| 1 Algorithm text (§3.2 steps) | verified against BS.1770-5 Annex 1 (rows 1-13, 15); one wording fix: LUFS/LKFS equivalence should cite Tech 3341, not BS.1770 |
| 2 48 kHz digits | verified (rows 4-5) |
| 3 Prototype parameters and formula | verified as libebur128's constants (MIT); not ITU method; consistent with ITU's other-rate rule |
| 4 Gating changed in -5? | verified unchanged vs -4 (row 16) |
| 5 Tech 3341 analogy | verified for signal and tolerance; EBU files are 48 kHz, test 16 is a 44.1 kHz analogue |
| 6 15 ms fade | out of scope of this check; still unverified |

Suggested b36 text edits (for the owner of b36, not made here): drop the [unverified] marks in §3.2 and §3.3 for
items 1-4; add "the -0.691 offset cancels the gain at 997 Hz (BS.1770-5 Note 1)"; add the pure-tone caveat; note
Tech 3341 signals are 48 kHz.

## Draft source-register entries (repo style; not added to the register)

The register is `docs/lab/engineering/research/source-register.md` with one JSON per source under
`register/sources/`. BS.1770-5 is already **S883** (official page level, MG-500) and Tech 3341 v4 is **S540**
(full text, MG-517). Research does not take S-ids or edit the register; engineering adds these when the listening
tool gets its MG id. Proposed: upgrade S883 to full text (new claim lines), and add one new entry for libebur128.

**S883 (upgrade)** International Telecommunication Union, Radiocommunication Sector (ITU-R) (2023). *Recommendation ITU-R BS.1770: Algorithms to measure audio programme loudness and true-peak audio level*. ITU-R Recommendation BS.1770-5 (11/2023). No DOI; <https://www.itu.int/rec/R-REC-BS.1770>. Accessed 2026-12-10; verification: full text (One read-only fetch of the official PDF R-REC-BS.1770-5-202311-I on 2026-12-10 (research agents-1210b b43); Annex 1 pp. 2-7 read; Annex 1 compared word by word with BS.1770-4 (10/2015); the PDF was not committed)

- Claim (Annex 1 pp. 2-7, Tables 1-3, eqs. (1)-(7)): Programme loudness is the K-weighted (two cascaded second-order stages: a head shelf and an RLB high-pass), channel-weighted (L, R, C 1.0; surrounds 1.41; LFE excluded) mean square, gated in 400 ms blocks with 75% overlap, first at -70 LKFS absolute and then at 10 LU below the absolute-gated loudness; energies are averaged before the log, with offset -0.691 that cancels the K gain at 997 Hz. Coefficients are given for 48 kHz only; other rates must give the same frequency response.
- Method: International standard (measurement algorithm); compliance test material is referred to Report ITU-R BS.2217.
- Limitations / opposing findings: Not suitable in general for the subjective loudness of pure tones (p. 7); measured loudness is an estimate with listener and material uncertainty (Note 1); no coefficients or design method for 44.1 kHz; the Annex 1 algorithm is unchanged from BS.1770-4, -5 adds Annex 4 for object-based audio.
- Provenance / licence: ITU Recommendation, free download; paraphrased; coefficient values are numeric facts used for a conformance test; no text copied.
- Design hypothesis: Logging BS.1770 integrated loudness beside RMS matching exposes pairs whose perceived level differs despite equal RMS (frequency-weighting effect), without re-matching and so without hiding note-driven level changes.
- Alternatives: RMS only (no frequency weighting); LUFS matching per side (rejected by rulings §34: RMS stays the method).
- Test: listening tool tests 16-22 of b36 §8 (planned; test 20 pins Table 1-2 digits at 48 kHz); existing MG-500 tests unchanged.
- Decision: MG-500 (unchanged) and protocol O amendment O8 listening packet: log `lufs_integrated` per excerpt, flag part A pairs more than 1.0 LU apart, never re-match.
- Informs: MG-500; O8 listening tool (MG id pending)

**S1xxx (new)** Jan Kokemüller (2011-). *libebur128: a library implementing the EBU R 128 loudness standard*. GitHub jiixyj/libebur128, file `ebur128/ebur128.c` (filter initialisation). No DOI; <https://github.com/jiixyj/libebur128>. Accessed 2026-12-10; verification: repository page (Read-only fetch of ebur128.c and COPYING on master, 2026-12-10, research agents-1210b b43)

- Claim (ebur128.c, K-weighting filter initialisation): The library re-designs both K-weighting stages at the stream's own sample rate by a pre-warped bilinear transform from fixed analog prototype parameters (shelf f0 1681.974450955533 Hz, gain 3.999843853973347 dB, Q 0.7071752369554196, Vb exponent 0.4996667741545416; high-pass f0 38.13547087602444 Hz, Q 0.5003270373238773). At 48 kHz these reproduce BS.1770 Tables 1-2 to the printed 14 places (research scratch check).
- Method: Open-source implementation; constants are a fit to the ITU 48 kHz filters.
- Limitations / opposing findings: Not ITU text and not an ITU-endorsed method; the fit's origin is not documented in the file; at 44.1 kHz the cascade differs from the ITU 48 kHz response by at most 0.0053 dB from 20 Hz to 16 kHz (scratch check), which meets ITU's "same frequency response" rule closely but is not a conformance claim.
- Provenance / licence: MIT (COPYING, Copyright (c) 2011 Jan Kokemüller); only the published numeric constants and the standard bilinear formula are used; no code copied.
- Design hypothesis: Deriving the 44.1 kHz coefficients from these prototypes at start-up, and pinning both the 48 kHz reproduction and the 44.1 kHz values in a test, makes the LUFS log reproducible and checkable against the ITU tables.
- Alternatives: Resample excerpts to 48 kHz and use the ITU tables directly (adds a resampler); fit 44.1 kHz coefficients ourselves to the 48 kHz response.
- Test: b36 §8 test 20 (coefficients at 44.1 kHz to 1e-12; at 48 kHz to Table 1-2 printed digits).
- Decision: O8 listening tool computes coefficients at the render rate from these constants and logs them.
- Informs: O8 listening tool (MG id pending)

S540 (Tech 3341 v4) needs no new entry; if its claim list is extended, add: "Table 1 case 1 (§2.9): stereo 1000 Hz,
-23.0 dBFS peak per channel, 20 s gives I = -23.0 ± 0.1 LUFS; the minimum-requirement signals are supplied at 48 kHz;
v2 changed the relative gate from -8 to -10 LU."
