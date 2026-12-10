# B119: listening packet protocol (LP1) for the MG-1140 packet tool

Draft by a research doc-only agent, 2026-12-10. Doc-only and outcome-blind: no build, binary, token or paid call; no
song, index, result, cells file or run folder opened. The only thing run was research's own `b64/draw_codes.py` on
synthetic CSVs in a scratch folder (section 10). It adds no new rule; it gathers the protocol from: b5 Revision 2
(`agents-1210b/b5-listening-packet-spec.md`) with runbook b64 §6 as Revision 3; runbook `b64/runbook.md` (steps 1-13,
stop rules §9); rulings `rulings-2026-12-10.md` §34, §44, §50, §66 (G1-G8), §67; the MG-1140 spec on
`round8/specs-mg1140` (`specs/1140-mg-1140-listening-packet/`); protocol O amendments O4 and O8; the CLAUDE.md research
section (blind A/B); and the manuscript's limitation items on the listening packet.

Where the brief and the texts of record differ, the texts of record win:

1. **Loudness.** Levels are matched by RMS to -23.0 dBFS with a -1.0 dBFS peak ceiling (§34, b5 §15). BS.1770-5
   integrated loudness is measured and logged only; a pair over 1.0 LU apart is flagged, never re-gained.
2. **Seeds.** Not picked at packet time: §34 O-h fixed `draw_seed` 20261210 (which songs) and `order_seed` 20261211
   (sides, order, codes; §44) before any song is known, the stronger guard against cherry-picking.
3. **Key custody.** Before listening the key stays outside the listener folder, under `C:/GIT/MidiGenesis-out/listening/LP1/`,
   uncommitted (b5 §7; b64 §3, steps 6, 7, 13); only hashes are committed. After unblinding, key, log and sheet go to the private MidiGenesis-out repo (b5 §10), never this repo.

## 1. Purpose and status

- One blind session by the owner, at most 60 minutes (O4). Part A: F vs O pairs of protocol O (preference). Part B: a
  garbage screen of 10 excerpts across the paid lanes.
- **Descriptive only**: "one listener's preferences (owner), exploratory; garbage screen" (b5 §10). Never evidence for
  a claim, never an outcome, never pooled with metrics, validates no metric (O4 item 5; manuscript item 16). **No human-participant study** (owner decision); no other listener. Until the sheet is
  locked every text says the session has not run; no listening is described that did not happen.
- Not run of record: MG-1140 on a hash-pinned round8 build (§67), labelled "exploratory listening; round8 build, not
  main". Songs come from the frozen and later lines; only packaging and render path are newer.

## 2. Start conditions (b64 §1; all must hold)

Lane O has ended (research's verdict recorded); no quiet window runs (offline, 0 USD); MG-1140's own tests pass on the
copied-out build with its bin-manifest sha256, including S1 (section 10) and S2 (BS.1770-5 within 0.1 LU), never the
frozen bin-root, reserve build, freeze, gate or slot trees; no path contains "holdout" (tool and oracle both refuse).
## 3. Item selection rule (fixed before any render)

All inputs are committed to research/paper in one commit before the tool runs (b64 step 5): `pairs.csv`, `pool.csv`,
`lp-config.json`, `limitation.txt`, `report-table.md`. Research fills the CSVs from run-log rc lines and the path and
sha256 columns of index files only. No song is opened, played or scored to choose items.

- **Part A (at most 20 pairs, one per brief).** Rows are the protocol O F/O pairs: 20 briefs x seed labels 4 and 5. F
  points into M3, O into the O folders. A row is `complete` only when both rc are 0, both songs were committed and both are indexed `.mid` files (§34 O-d;
  b64 step 2). Per
  brief: two complete rows give one pick by `below(2)` on the draw stream; one complete row is used; none drops the
  brief. More than 20 briefs: pinned partial Fisher-Yates of 20, re-sorted by brief id.
- **Part B (10 items, stratified by lane).** Lanes in config order: `M` (every frozen-build `midi/M*` batch with a
  committed song, §66 G2), `T1`, `T1b`, `T2`, `RR` (`rc1-supp/RR/<line>`, songs from `rc1-supp/songs/index.csv`,
  §67). There are no O production folders (§67), so `O-prod` has no rows. O comparison and O-min songs are out (§34).
  Undrawn songs of other arms stay out (§66 G2). `.mid` rows only; part A songs (either side) dropped; a sha256 seen in
  two lanes kept under the first. One pick per present lane, then a fill to 10 from the rest; all songs if fewer than 10.
- `pool.csv` is derived from the lane `index.csv` files in `lp-config.json` (§66 G5; the tool refuses a mismatch, `listen.pool_mismatch`, per MG-1140 T017); drawn
  songs are re-hashed before use. No cherry-picking: nothing is added, removed, swapped or re-drawn after the draw; a
  refusal stops the packet (b64 §9) and it is rebuilt from the same committed inputs and seeds, never new seeds.

## 4. Order and blinding (b5 Revision 3 = b64 §6; contract `draw-and-digests.md`)

- xoshiro256** via SplitMix64, unbiased `below(n)`; full shuffle from the back, partial draw from the front. Order
  stream calls: side list (floor(n/2) "O on A" then ceil(n/2) "O on B") shuffled onto pairs in brief order; trials
  shuffled to A01..An; part B picks (stratum, then fill) shuffled to B01..Bm; codes A01..An then B01..Bm, 6 characters
  from `23456789ABCDEFGHJKMNPQRSTUVWXYZ`, a used code redrawn whole.
- Names `A07_K4TQ9M_A.wav` / `_B.wav` (one code per trial), `B03_X8RW2C.wav`; no arm, lane, brief, seed, build,
  commit, branch, version or section label in any name or file. Digests: `selection_sha256` = sha256 of the ASCII bytes of
  `json.dumps({"part_a": [...], "part_b": [...]}, sort_keys=True)` with default `", "` / `": "` separators, part A =
  the chosen `pair_id` strings in code-point order (a string sort: `"10"` before `"2"`, pinned by G1/G2), part B = the
  picked source sha256 strings sorted (`b64/draw_codes.py`; the MG-1140 contract writes only `[..]`); and
  `mapping_sha256` (sorted `<name>TAB<source sha256>` lines, LF, final LF); packet id `lp1-` + its first 16 hex.
- **Cross-check (b64 step 9):** research's `draw_codes.py` on the same CSVs, key outside the packet, must print the
  tool's `mapping_sha256`; if not, stop and hand nothing over.

## 5. Render and loudness settings (recorded in `build.log`, `key.json`, `provenance.json`)

| Setting | Value |
|---|---|
| Renderer | MG-294 FluidSynth backend, approved FluidR3_GM SoundFont (sha256 from the approval manifest), 44,100 Hz, stereo, gain 0.6, reverb and chorus off, one core. MG-284 oscillator only by a dated research ruling for the whole packet; no mixing, no silent fallback |
| Excerpt | 45.0 s from the first bar line at or after 30% of the song length (bar 1 when the song is under 60 s); padded with silence if short (`pad_seconds`) |
| Fades | 15 ms linear fade-in (662 frames; length still unverified against a primary source, §66 G7); 1 s linear fade-out |
| Level | RMS gain to -23.0 dBFS, -1.0 dBFS peak ceiling (`peak_limited`); any clipped sample fails the build |
| Silence | RMS at or below -119 dBFS kept as silence, gain 0, flag `silent`; a song with no notes is rendered as 45 s of silence, flag `no_notes`; loudness undefined for both (b5 §5, §5.1; b64 §5). `garbage` includes silent |
| Format | 16-bit PCM WAV, 1,984,500 frames, 7,938,044 bytes, 44-byte header, no metadata chunk; one shared file time |
| Loudness log | BS.1770-5 Annex 1 on the decoded 16-bit samples, K-weighting at 44.1 kHz from b5 §5.3 constants, gates -70 LUFS and -10 LU; stored to 0.01 LU |

Tolerances: a non-silent, non-limited excerpt is within 0.05 dB of -23.0 dBFS RMS (MG-1140 SC-004); the measure is
within 0.1 LU on the BS.1770 reference tones (§67); a part A pair whose two values differ by more than 1.0 LU (or with
an undefined side) is flagged and listed, not re-gained. Recorded per run: renderer name and version, library and
SoundFont sha256, coefficients (17 digits), both seeds, every input sha256, branch, commit, bin-manifest sha256 and
the label. These live only in the key folder; `mg_evidence listening-check` scans the listener folder for any of them.

## 6. Hand-over and the session

- Pre-listening commit (b64 step 10), hashes only: both seeds; sha256 of `lp-config.json`, `pairs.csv`, `pool.csv`,
  `limitation.txt`, `report-table.md`, `draw-key.json`, `key.json`, `packet-manifest.json`; `selection_sha256`,
  `mapping_sha256`. Nothing that names a code, side or song. This commit and the texts commit precede the session.
- `listening-check` exits 0; the owner gets one path (`C:/GIT/MidiGenesis-listening/LP1/packet/`) and nothing on arms,
  builds, lanes, counts or the draw. The operator never plays a WAV or reads the key. README (b5 §8, §66 G6): part A,
  a 1-2 minute pause, part B; a 60-minute timer with a hard stop (unanswered = "not rated"); part B is cut first.

## 7. What the owner records (sheet v2, b5 §9)

| Field | Values |
|---|---|
| `provenance` | `owner-run` (fixtures use `synthetic-test`, which never counts as owner listening) |
| `session_start_est`, `pause_start_est`, `pause_end_est`, `session_end_est`; `part_b_stopped_after` | clock times, Eastern; blank or the last part B item reached |
| per item `choice` (A) / `rating` (B) | `A`, `B`, `none` (valid; do not guess) / `usable`, `weak`, `garbage` (unmusical, broken or silent); blank = not rated |
| per item `time_est`, `reason` | `HH:MM:SS` asked (README) when the answer is entered, `HH:MM` accepted, 24 h Eastern; a malformed or out-of-order time is counted (`time_invalid`, `time_order_break`), never refused (b5 §9); optional one line, at most 200 characters |

## 8. When the key is opened

Only after the owner returns `sheet.csv` and research commits "ratings locked, sheet sha256 <h>, <EST time>; texts
commit <sha> is earlier than session_start_est: yes/no". Then `studio listen unblind --packet-id <id> --key-dir <dir>
--sheet <sheet> --locked-sha256 <h> --of-record`, which refuses a changed sheet, limitation or report table, a wrong
packet id and a non-`owner-run` sheet. If the session never runs, the key is never opened and the record says "not run".

## 9. How results may be reported

- Counts only, each with its n: part A O preferred / F preferred / no preference / not rated (n = pairs); side A
  chosen; the same for the first and second halves; part B usable / weak / garbage / not rated, overall and per lane
  (n = items); LUFS-flagged pairs; same-section-type pairs; session, pause and stop facts.
- No test, p-value, interval, effect size, ranking or pooling ("counts only", O4 item 5; no MG-632 ranking, §34). The committed `limitation.txt` line goes beside every
  report of the counts, unchanged. Label: "one listener's preferences (owner), exploratory; garbage screen".
- Each `garbage` item is a process-defect follow-up (lane, build, brief, seed, path, sha256, flags), not a quality
  estimate. Counts go to the O report on research/paper; key, log, sheet and draw key go to MidiGenesis-out.

## 10. Golden draw fixture owed to MG-1140 S1 (tasks T003-T005)

Research supplies the expected values; engineering pins them in `draw-expectations.json` and CTest never runs Python
(spec Clarifications Q3). Oracle: `b64/draw_codes.py`, sha256 `a58c07ce00520aa81f98dd31a31ee076efd48988aa97c642ba9a6bdcb98e3837`
(last changed in 9c030d28e; values computed on research/paper at 2b53c3a4d). Run: `python -I -B draw_codes.py --pairs
P --pool Q --key K --packet-dir D --order-seed S` with default lanes `M,T1,T1b,T2,RR,O-prod` and `--draw-seed 20261210`.

Inputs (all synthetic; `h(x)` = lower-case hex sha256 of the UTF-8 string x; CSV UTF-8, LF, no BOM, minimal quoting):

- `pairs(B, two, one)`: header `pair_id,brief_id,seed_label,f_file,f_sha256,f_rc,o_file,o_sha256,o_rc,complete`;
  for b in 0..B-1 (brief `brief-%02d`) and seed in 4, 5: pair_id = running count from 1; `f_file`
  `C:/synthetic/F/<brief>-s<seed>.mid`, `f_sha256` h("F"+brief+seed); `o_file` `C:/synthetic/O/<brief>-s<seed>.mid`,
  `o_sha256` h("O"+brief+seed), `o_rc` 0. The row is complete (`f_rc` 0, `yes`) when b < two, or b < two + one and
  seed is 4; otherwise `f_rc` 3, `no`. (Same as `pairs_rows` in `b64/test_draw_codes.py`.)
- `pool(sizes, extra)`: header `lane,file,sha256`; per lane in default order with size n: rows
  `C:/synthetic/<lane>/song-%03d.mid`, h(lane+i) for i < n, then one `C:/synthetic/<lane>/plan.json`, h(lane+"plan")
  row (non-`.mid`, must be skipped); then the extra rows.

| Set | pairs | pool | order seed | n / O on A / m / lanes / dups | `selection_sha256` | `mapping_sha256` |
|---|---|---|---|---|---|---|
| G1 | (20,14,4) | (30,8,6,24,12,1) | 20261211 | 18 / 9 / 10 / 6 / 0 | `95a5f9231cdeca30581273b4a7e792701f4cb97b9aac92e6f11a3cc70a392c6e` | `dac92107acfa46529e3dd8007ac2f979cd86e363e03579a5558d7ce93ade6a52` |
| G2 | (25,25,0) | as G1 | 20261211 | 20 / 10 / 10 / 6 / 0 | `d2a55bdf0fc4381d3f17f7981d48d2581a044f348ab8e4f23c7f00a189af681c` | `0f179fc120bdc18fff439d82e3bea10735db5c9b3a833b2d548ac97b53fa0a75` |
| G3 | as G1 | as G1 | 20261212 | 18 / 9 / 10 / 6 / 0 | as G1 (unchanged) | `53707f26a4f5c229bb63ba7b85eb9b9386821a59abb29601f82e97494d5e56d6` |
| G4 | (3,2,1) | (4,0,2,0,0,0) + `RR,C:/synthetic/RR/dup.mid,h("M1")` | 20261211 | 3 / 1 / 6 / 2 / 1 | `23e9057855ed02006dbff0a4668b4aae8337658e0b65ea057fa495ec7324c146` | `f54180de5c50b80992650f5cfcf64c345df2cfbecbace3438f88ea34a96cc4f8` |
| G5 | (4,0,0) | as G1 | 20261211 | 0 / 0 / 10 / 6 / 0 | `a3b479665efba1ee79c0784fe2f633af0adab7e6f944cadb5e73952def5d0914` | `c55c3a73fb5e0983aaafef112db297c20d0cce162e01141396a381a48fb8cfc2` |

Input and oracle-key hashes (pin the CSV bytes; the oracle key's own format is not the tool's `key.json`):

| Set | `pairs.csv` sha256 | `pool.csv` sha256 | oracle key sha256 |
|---|---|---|---|
| G1 | `5c416479329d6165c8f00e89af1d8e91a03016b334c69e26fcac2071b3196b28` | `c2c274c686a35c420656c6e4b01e82870060fa6f25534f7bcbde8d2d2c00dedc` | `e2c9fa3fc409489811c9dcb5687e3e354db6d4880d248f670f04e4929f55995a` |
| G2 | `ede967a197b423c5f3aaeab2f2b84b49ee56e558c0df9047c46634a6bb1f3c47` | as G1 | `1ba95aa57e8323265e21ca763835fe3ebd2eacc81cd24f153b6d490652a85172` |
| G3 | as G1 | as G1 | `225d613d3ec9d5c66ddb1a3596f65a46cc4f9648fcdbac80e60c4725391953d1` |
| G4 | `5f28d50bd653dfdbd36efdda8fdfb397e5174d22fb20bb6e2114e1907dfefbb2` | `f80ddd2498e73f3ae963afee8cf4eb8cd2295027bb7a3921adbc25505cf6163c` | `ca71fee95eababaff02ae66b288c951cd62084b1c4f72c7b0ead16f1fe9a9d93` |
| G5 | `0b6b4fb04c34552c49aed6085e655a773bac40cba0ccac0836d8509b9a663619` | as G1 | `bd75f0af679a78d8eb6bcdb637b36ea5c26df3d101b44888cdc8c4b67a0a904a` |

G4 full mapping (item code: source; sha256 prefixes, full values from h()): A01 JETE8X: brief-00 s4, O on B (A
`8a193bc39703` F, B `7d3e20d2212d` O); A02 X6YR6S: brief-01 s5, O on A (A `065bb9074d78` O, B `ada114bb28af` F); A03
NZB3M3: brief-02 s4, O on B (A `1acde88904ec` F, B `8a421431562c` O); B01 HM5V8D, B02 4WW5CF, B03 XQ8EKB, B04 MUBABW:
M song-000, -001, -003, -002; B05 SXEKH9, B06 VUWNPH: T1b song-000, -001.

Coverage: G1 one-row and dropped briefs, even n; G2 the 20-of-25 partial draw; G3 order seed changes mapping only; G4
odd n, empty lanes, a cross-lane duplicate (kept in M), pool under 10, non-`.mid` rows; G5 n = 0. Code collision: open point for engineering (MG-1140 T004/SC-001 ask for a seed search and a
pinned collision set; research's view: no seed search is owed (about 2M order seeds per hit at 30 codes); S1 plants a stream that repeats a code and checks the
whole code is redrawn (US1 scenario 4), as `new_code()` does; engineering decides). SC-001: tool equals oracle on G1-G5 by both digests.

Set names vs MG-1140 T003 (`round8/specs-mg1140` at c43d9a8a0, `git show`): **G1 = A** (20 briefs, 14 two-seed, 4
one-seed, 2 none); **G2 = B** (25 briefs); **G4 = D** (pool of 7 `.mid` rows, 6 kept after the cross-lane duplicate);
**C** is covered only jointly: G1's pool has the 6 lanes, the one-song lane (RR) and the non-`.mid` rows, the cross-lane
duplicate is only in G4's pool, so no single G set has all three (open: engineering either accepts the split or research
supplies one combined C set); **G3** (order seed only, T005's selection-unchanged test) and **G5** (n = 0) are extra;
**E** (collision) is open (above). SC-001/T005 also compare codes, sides and order: b119 gives them in full for G4 only;
for G1-G3 and G5 they come from the oracle key at the pinned commit (T004).

## 11. Open points (none blocks drafting)

- §67 wants the packet manifest to name branch, commit and manifest sha256; the MG-1140 spec puts them in
  `provenance.json`, which pins the listener manifest's sha256 and keeps the listener folder blind. Research view: this
  meets §67; to confirm in the next rulings pass. §67 names MG-1102's render path, the spec MG-294/MG-284: engineering
  to confirm they are one path. G7 (15 ms fade-in source) stays open and does not block.

- 2026-12-10 ~16:10 EST: b125 non-writer review applied (F1 key path in MidiGenesis-out uncommitted, F2 collision test as an open engineering point, F3 unsourced exception removed); fixtures G1-G5 reproduced independently, unchanged. Minors F4-F10 open.
- 2026-12-10 ~16:16 EST: b125 minors applied (wording only, no fixture value changed): F4 `.mid` in `complete` (§3); F5 `listen.pool_mismatch` cited to MG-1140 T017 (§3); F6 Silence row (§5); F7 `time_est` parser rule (§7); F8 exact `selection_sha256` content (§4); F9 G1-G5 to T003 A-E mapping, C split across G1/G4 and E open (§10); F10 sources beside the no-test list (§9). All F1-F10 closed or listed open.
