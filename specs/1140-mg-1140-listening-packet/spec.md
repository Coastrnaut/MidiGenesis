# Feature Specification: Listening packet per b5 Rev 3 (MG-1140)

**Feature Branch**: `round8/specs-mg1140` (spec folder `specs/1140-mg-1140-listening-packet`)

**Created**: 2026-12-10

**Status**: Draft (doc-only pass: specify..analyze; implement is a later slot)

**Input**: User description: "MG-1140 'Listening packet per b5 Rev 3': `studio listen packet`, `studio listen
unblind`, `mg_evidence listening-check`, BS.1770-5 integrated loudness with the derived 44.1 kHz coefficients, the O8
details (15 ms fade-in, LUFS per excerpt, section at the 30% start, a time stamp per trial, a pause between A and B),
the b5 Rev 3 draw (runbook b64 §6: partial Fisher-Yates variant, list order, call order, redraw on code collision),
`mapping_sha256` printed for research's draw_codes.py, a packet manifest naming branch, commit and bin-manifest sha256
labelled 'exploratory listening; round8 build, not main', the key always outside the listener folder."

Sources (all read with `git show` on origin/research/paper; never edited here):

- `docs/lab/research-review-audit/agents-1210b/b5-listening-packet-spec.md` Revision 2 (the spec of record, "b5"
  below), with runbook `agents-1210b/b64/runbook.md` §6, which rulings §66 G3 adopt as **b5 Revision 3** text.
- `agents-1210b/b64/draw_codes.py` (research's independent draw oracle; stays on research's side) and its tests.
- `agents-1210b/b43-bs1770-primary-check.md` (BS.1770-5 primary check; draft source-register entries).
- `docs/lab/research-review-audit/rulings-2026-12-10.md` §34 (defaults, O-h seeds), §44 (order-stream scope), §50
  (BS.1770 primary check done), §66 (G1-G8 gap rulings), §67 (this id; hash-pinned round8 build accepted).
- Base features: MG-1045 (`specs/1045-mg-1045-kit-paired-checks-listening`, the MIDI-only `kit packet`), MG-294
  (FluidSynth backend), MG-284 (blind stimulus prep), MG-632 (owner A/B loop, key-outside check), MG-1012 (release
  folder manifest format used for the bin-manifest).

## Clarifications

### Session 2026-12-10

Resolved by the doc-only agent with reversible defaults (no blocking questions; each is a lead decision the owner or
research may reverse).

- Q: Where do the build branch, commit, bin-manifest sha256 and the label "exploratory listening; round8 build, not
  main" go, given that b5 keeps build words out of the listener folder and the brief's acceptance forbids a build or
  version leak there? → A: In `provenance.json` and `build.log` in the key folder, which also hold the sha256 of the
  listener's `packet-manifest.json`; the listener manifest keeps b5's content (names, sizes, WAV sha256). This
  satisfies §67 ("the packet manifest names branch, commit and manifest sha256") through the provenance record that
  pins the listener manifest, and keeps the listener folder blind.
- Q: Does this feature extend MG-1045's `mg_evidence kit packet` or add the b5 commands? → A: It adds `studio listen
  packet|unblind` and `mg_evidence listening-check` as b5 §12 names them; MG-1045's MIDI-only `kit packet` stays
  unchanged. Shared rules (key outside, leak scan, path checks) are reused from MG-632/MG-1045 code, not copied twice.
- Q: How do product tests check agreement with research's draw_codes.py without adding Python to the product? → A:
  The planted CSV sets live in the product test resources; their expected `selection_sha256`, `mapping_sha256` and
  per-item codes/sides/order are pinned in an expectations file whose values come from one run of draw_codes.py at a
  named research/paper commit (recorded in the file, with the script's sha256). CTest never runs Python; research
  re-runs draw_codes.py independently (runbook step 9).
- Q: When may `studio listen unblind` accept a sheet that is not `owner-run`? → A: By default it accepts
  `synthetic-test` sheets and labels `counts.json` synthetic; with `--of-record` it refuses anything but `owner-run`
  (`listen.not_owner_run`).
- Q: Where does the "build" of a garbage item's source song come from? → A: From an optional `build` field per lane in
  `lp-config.json` (for example `frozen 3190b5597` or a v2 sha) and the arm for part A songs; when absent the defect row
  says `unknown`. The tool never infers it from song content.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Draw the packet exactly as research's oracle does (Priority: P1)

Research gives the tool a committed packet config (pair list, lane index files, two seeds). The tool chooses the 20
part A pairs and the 10 part B songs, assigns sides, orders the trials and gives every file a blind code with the
b5 Revision 3 algorithm, so research's independent `draw_codes.py` reproduces the same key. The tool prints
`selection_sha256` and `mapping_sha256` so research can compare without opening either key.

**Why this priority**: rulings §66 G3/G4 and §67 acceptance: runbook step 9 stops the packet if the two digests
differ; without an identical draw nothing can be handed to the owner.

**Independent Test**: run the draw on planted `pairs.csv` / pool fixtures; run `draw_codes.py` on the same CSVs; the
two `mapping_sha256` and `selection_sha256` values are equal, and the tool's key lists the same codes, sides and order.

**Acceptance Scenarios**:

1. **Given** a planted pair list of 20 briefs (14 with two complete seeds, 4 with one, 2 with none) and seeds
   20261210 / 20261211, **When** the packet draw runs, **Then** 18 pairs are drawn, one per brief, O is on side A in
   9 pairs, and `mapping_sha256` equals the value `draw_codes.py` prints for the same inputs.
2. **Given** a 25-brief pair list, **When** the draw runs, **Then** 20 pairs are kept by the pinned forward partial
   Fisher-Yates and re-sorted by brief id, matching `draw_codes.py`.
3. **Given** a different `order_seed` only, **When** the draw runs, **Then** `selection_sha256` is unchanged and
   `mapping_sha256` changes.
4. **Given** a planted generator state that produces a code already used, **When** codes are drawn, **Then** the whole
   6-character code is redrawn from the order stream, exactly as the oracle does.

---

### User Story 2 - Build the listening folder with one renderer and fixed audio rules (Priority: P1)

`studio listen packet` renders every drawn song once through the single existing render path (the MG-294 FluidSynth
backend with the approved FluidR3_GM SoundFont; the MG-284 oscillator only by a dated ruling for the whole packet),
cuts a 45 s excerpt from the first bar line at or after 30% of the song, applies a 15 ms fade-in and a 1 s fade-out,
RMS-matches to -23 dBFS with a -1 dBFS peak ceiling, writes 16-bit WAVs with neutral names, and writes README, blank
sheet v2, playlists and the listener manifest into the packet folder; the key, build log and provenance manifest go to
a key folder outside it.

**Why this priority**: b5 §4-§9; the owner's 60-minute session needs these exact files.

**Independent Test**: build a packet from planted MIDI fixtures through the oscillator and through MG-294's fake
FluidSynth library; check file list, sizes, frames, fades, loudness and key fields.

**Acceptance Scenarios**:

1. **Given** a planted 4/4, 120 bpm, 100-bar song (L = 200 s), **When** it is excerpted, **Then** the start is bar 31
   (60.0 s exactly) and the key records `start_fraction` 0.3000.
2. **Given** any drawn song, **When** the packet is written, **Then** every WAV has 1,984,500 frames and 7,938,044
   bytes, frame 0 is 0, frames 1..661 are the gained samples times i/662 (within 1 LSB) and the last 44,100 frames fall
   linearly to 0.
3. **Given** a song whose notes end in its first 10%, **When** it is excerpted, **Then** a silent excerpt is written
   and flagged `silent` (gain 0, LUFS undefined), not refused.
4. **Given** a key folder equal to, inside or a case variant of the packet folder, **When** the command runs, **Then**
   it refuses `listen.key_inside` before writing anything.
5. **Given** the FluidSynth library or approved SoundFont is missing, **When** the command runs without
   `--renderer osc`, **Then** it refuses `listen.renderer_unavailable` and never falls back by itself.

---

### User Story 3 - Log BS.1770-5 integrated loudness per excerpt (Priority: P1)

After the 16-bit encode, every excerpt's integrated loudness (ITU-R BS.1770-5 Annex 1, K-weighting re-derived at
44.1 kHz with libebur128's published prototype constants) is measured on the written samples and stored in the key
(0.01 LU rounding) and build log (unrounded). Part A pairs more than 1.0 LU apart are flagged and listed; nothing is
re-gained.

**Why this priority**: O8 item 2; §67 acceptance "BS.1770-5 matches the reference values within 0.1 LU".

**Independent Test**: call the loudness measure on planted tone buffers (b5 tests 16-22).

**Acceptance Scenarios**:

1. **Given** a 20 s, 44.1 kHz stereo 1000 Hz sine at -23.0 dBFS peak per channel, **When** it is measured (float and
   after 16-bit encode), **Then** the result is -23.0 ± 0.1 LUFS.
2. **Given** that tone followed by 20 s of silence, **Then** -23.0 ± 0.1 with 397 blocks and 200 kept; **given** the
   tone then 20 s at -40 dBFS, **Then** -23.0 ± 0.1 (the relative gate is applied).
3. **Given** the sample rate 44100, **When** the coefficients are computed, **Then** they equal b5 §5.3's 44.1 kHz rows
   to 1e-12; at 48000 they equal BS.1770-5 Tables 1 and 2 to the printed digits.
4. **Given** a 45 s excerpt, **Then** 447 gating blocks are counted; **given** a silent excerpt, **Then** loudness is
   null, `lufs_undefined` is set and its pair gets `lufs_pair_flag = true`.
5. **Given** planted pair loudness differences of 1.01, 1.00 and 0.99 LU, **Then** only the 1.01 pair is flagged.

---

### User Story 4 - Check the folder before hand-over (Priority: P1)

`mg_evidence listening-check` reads the packet and key folders and confirms the packet is well formed and blind: key
outside the packet, no forbidden path, every WAV 45 s / 44.1 kHz / stereo / 16-bit / equal size, hashes equal to the
manifest and the key, unique codes, side balance within 1, at most one pair per brief, every present lane covered, and
a leak scan of every listener file name and every byte of every listener file that finds no arm, lane, brief, seed,
source path, build, commit, branch, version or section label. It renders and writes nothing.

**Why this priority**: runbook step 8; the brief's acceptance "a scan of the listener folder finds no arm, seed, build
or version leak".

**Independent Test**: run it on a correct planted packet (exit 0), then on copies with one planted defect each.

**Acceptance Scenarios**:

1. **Given** a correct planted packet, **When** the check runs, **Then** it exits 0 and reports the counts checked.
2. **Given** a packet whose README was edited to contain the build commit or a lane name, **When** the check runs,
   **Then** it fails `listen.check.leak` naming the file and the field kind (never the value of a key field).
3. **Given** a WAV one frame short, a changed WAV byte, or two equal codes, **When** the check runs, **Then** it fails
   with `listen.check.format`, `listen.check.hash` or `listen.check.codes` respectively.

---

### User Story 5 - Unblind only against a locked sheet (Priority: P2)

After the owner returns `sheet.csv` and research commits its sha256, `studio listen unblind` joins the sheet with the
key and writes `results.csv` and `counts.json` beside the key: descriptive counts only (part A O/F/none/not rated, side
A chosen, halves; part B usable/weak/garbage/not rated overall and per lane; LUFS flags; section-type matches; time
stamp and pause counts; the limitation text copied unchanged). It refuses a changed sheet, a changed limitation or
report table, and a non-owner-run sheet for a report of record.

**Why this priority**: b5 §10; needed after the session, not before hand-over.

**Independent Test**: planted synthetic-test sheets against a planted key.

**Acceptance Scenarios**:

1. **Given** a planted sheet choosing O in A01-A10 only, **When** unblind runs, **Then** first half O = 10, second half
   O = 0, and no p-value or test statistic appears.
2. **Given** a sheet edited after its locked sha256, **When** unblind runs, **Then** it refuses `listen.sheet_changed`.
3. **Given** a sheet with 2 blank, 1 malformed and 1 out-of-order time stamps, **When** unblind runs, **Then** it counts
   missing 2, invalid 1, order breaks 1 and does not refuse.
4. **Given** a `synthetic-test` sheet, **Then** `counts.json` is labelled synthetic and never as owner listening.

---

### User Story 6 - Provenance of a hash-pinned round8 build (Priority: P2)

The packet tool records which build made the packet: branch, commit and the sha256 of the copied-out bin-manifest
(MG-1012 manifest format), with the label "exploratory listening; round8 build, not main". It refuses to run when its
own executable is not listed in the given bin-manifest. This provenance lives outside the listener folder.

**Why this priority**: rulings §67 conditions for using a round8 build.

**Independent Test**: planted bin-manifest listing / not listing the running binary's sha256.

**Acceptance Scenarios**:

1. **Given** a bin-manifest that lists the running executable's sha256, **When** the packet is built, **Then**
   `provenance.json` in the key folder names branch, commit, bin-manifest sha256, the label, and the listener
   manifest's sha256, and `build.log` repeats them.
2. **Given** a bin-manifest that does not list it, **When** the command runs, **Then** it refuses
   `listen.bin_manifest` before reading any song.

### Edge Cases

- A pair list row marked `complete=yes` with rc not 0, a non-`.mid` file, a bad sha256, or the same song on both
  sides; a duplicate brief/seed: refused `listen.validation` (the same refusals as draw_codes.py).
- A brief with more than two complete seed rows: refused `listen.validation` (protocol O has seed labels 4 and 5 only).
- No complete pair at all: part A is empty (n = 0) and the packet holds part B only; fewer than 10 pool songs: all are
  used.
- Duplicate sha256 across lanes: kept once under the first lane in config order and logged; part A songs never enter
  part B.
- A pool row naming a lane not in the config: refused; non-`.mid` rows are skipped and counted.
- An input song whose bytes no longer match its sha256: refused `listen.input_hash`.
- Any input, output or key path containing `holdout` in any case: refused `listen.forbidden_path` before any file is
  read; no folder is listed that was not given.
- Song shorter than 60 s: start at bar 1; material ending before 45 s after the start: padded with silence, recorded as
  `pad_seconds` in the key only.
- A song with no notes: 45 s of silence, flagged `no_notes`.
- A marker label over 64 bytes: cut at a UTF-8 character boundary and flagged `section_label_truncated`.
- An existing key file or a non-empty packet folder: refused (never overwritten).
- Clipping after normalisation: the build fails.
- Mixing renderers in one packet: refused `listen.mixed_renderer`.

## Requirements *(mandatory)*

### Functional Requirements

**Inputs and refusals**

- **FR-001**: `studio listen packet --config FILE --packet DIR --key-dir DIR --bin-manifest FILE --build-branch NAME
  --build-commit SHA [--renderer fluidsynth|osc] [--json]` MUST read the b5 §2 config (`lp-config.json`): pair list,
  lane list with index files, optional `pool.csv`, `draw_seed`, `order_seed`, renderer paths, `limitation_text_file`,
  `report_table_file`. Exit codes follow the studio table (2 usage, 3 I/O, 5 validation, 7 refused).
- **FR-002**: Before reading any song the command MUST refuse: any path containing `holdout` (case-insensitive;
  `listen.forbidden_path`); a key folder equal to, inside or a case variant of the packet folder (`listen.key_inside`);
  an existing key file or a non-empty packet folder (`listen.exists`); a bin-manifest that does not list the running
  executable's sha256 (`listen.bin_manifest`); invalid pair or pool rows (`listen.validation`, rules of the Edge
  Cases).
- **FR-003**: Part B rows MUST be derived from the lane `index.csv` files named in the config (`file`/`path` and
  `sha256` columns only); when the config also names a `pool.csv`, the derived rows and `pool.csv` rows MUST be equal
  as sets of (lane, file, sha256), else refuse `listen.pool_mismatch` (rulings §66 G5).
- **FR-004**: Every drawn song's bytes MUST be re-hashed and compared with its listed sha256 before rendering
  (`listen.input_hash`).

**Draw (b5 §3 with b5 Revision 3 = runbook b64 §6)**

- **FR-005**: Random numbers MUST come from the product's seeded stream (xoshiro256** through SplitMix64, unbiased
  rejection `below(n)` with threshold `2^64 mod n`); a full shuffle runs from the back (for i = len..2: j = below(i),
  swap i-1 and j); a partial draw of k runs from the front (for i = 0..k-1: j = i + below(len - i), swap i and j; keep
  the first k).
- **FR-006**: The draw stream (seed `draw_seed`, 20261210) MUST make, in this order: (1) part A: complete rows grouped
  by `brief_id`, briefs in byte order, rows within a brief by seed label in byte order, `below(2)` for a brief with two
  rows; (2) if more than 20 briefs: partial draw of 20, re-sorted by brief id; (3) part B pool: lanes in config order,
  rows by file path in byte order, non-`.mid` skipped, songs drawn in part A (either side, by sha256) dropped, repeated
  sha256 kept under the first lane and logged; (4) more than 10 present lanes: partial draw of 10 lanes, kept in
  config order; (5) stratum: one `below(size)` pick per present lane in config order; (6) fill: partial draw of
  `10 - L` from the remaining pool (lanes in config order, then path).
- **FR-007**: The order stream (seed `order_seed`, 20261211) MUST make, in this order: (7) the side list of floor(n/2)
  "O on A" followed by ceil(n/2) "O on B", shuffled, assigned to the part A pairs in brief order; (8) the (pair, side)
  list in brief order, shuffled, numbered A01..An; (9) the part B list (stratum picks in lane order followed by fill
  picks in draw order), shuffled, numbered B01..Bm; (10) codes for A01..An then B01..Bm, each 6 characters
  `ALPHABET[below(31)]` with ALPHABET `23456789ABCDEFGHJKMNPQRSTUVWXYZ`, a code already used redrawn whole. Both sides of
  a part A trial share its code (`A07_K4TQ9M_A.wav`, `A07_K4TQ9M_B.wav`; `B03_X8RW2C.wav`).
- **FR-008**: The command MUST print and write to the key header and `build.log`: `selection_sha256` = sha256 of the
  ASCII bytes `{"part_a": [<pair_id strings sorted by byte order>], "part_b": [<sha256 strings sorted>]}` written with
  `", "` and `": "` separators and keys in that order (the bytes draw_codes.py produces), and `mapping_sha256` = sha256
  of the lines `<packet file name>TAB<source sha256>` over all 2n + m WAVs, sorted by byte order, joined with LF, with a
  final LF. The draw is written to the key before any audio is rendered and never looks at song content.

**Excerpt, render, loudness (b5 §4-§6, O8 items 1-3)**

- **FR-009**: Song length L MUST be the end of the latest note-off in seconds through the song's tempo map; start = bar
  1 when L < 60.0 s, else the first bar line at or after 0.30 L; the whole song is rendered once from tick 0 with the
  renderer's 1 s tail and the excerpt cut as frames `[round(S*44100), +1,984,500)`, padded with digital silence if the
  buffer ends early (`pad_seconds` in the key).
- **FR-010**: Step order MUST be cut, fade-in (linear, 662 frames, gain i/662), fade-out (linear, last 44,100 frames,
  last frame 0), RMS gain to -23.0 dBFS with -1.0 dBFS peak ceiling (`peak_limited` flag), 16-bit encode, loudness
  measure. An excerpt at or below -119 dBFS RMS is kept as silence with gain 0 and flag `silent`; a song with no notes
  gives 45 s of silence flagged `no_notes`. Any clipped sample fails the build.
- **FR-011**: Rendering MUST use only the existing render path: the MG-294 FluidSynth backend (44100 Hz, stereo, gain
  0.6, reverb and chorus off, one core) with the SoundFont approved by sha256 in the user-local approval manifest, or the
  existing oscillator for the whole packet with `--renderer osc`. No second renderer, no per-song program alignment,
  no silent fallback (`listen.renderer_unavailable`), no mixing (`listen.mixed_renderer`). The renderer used (name,
  version string, SoundFont sha256 or `midigenesis-osc-v1`) is recorded in the key header, `build.log` and
  `provenance.json`; the dated ruling that allows the oscillator is research's and is not checked by the tool.
- **FR-011a**: All renders and encodes MUST complete in `staging/` before any file is copied into the packet folder.
  If any render, encode or loudness step fails, the command exits non-zero (`listen.render_failed`, or
  `listen.clipping`), the packet folder stays empty, and `staging/` and `build.log` are kept for diagnosis.
- **FR-012**: Integrated loudness MUST follow ITU-R BS.1770-5 Annex 1: stereo, G_L = G_R = 1.0; two biquads per channel
  (shelf, then high-pass) in double precision with zero initial state; coefficients computed at the render rate from
  the b5 §5.3 prototype constants (shelf f0 1681.974450955533 Hz, G 3.999843853973347 dB, Q 0.7071752369554196, Vb
  exponent 0.4996667741545416; high-pass f0 38.13547087602444 Hz, Q 0.5003270373238773) and logged with 17 significant
  digits; 400 ms blocks every 100 ms, whole blocks only; absolute gate `l_j > -70`; relative gate 10 LU below the
  mean energy of the absolutely gated blocks (strict); energies averaged; -0.691 offset. It is measured on the decoded
  16-bit samples (`sample / 32768.0`). Undefined loudness (no block kept) is null with flag `lufs_undefined`.
- **FR-013**: For each part A pair the key MUST store `lufs_diff_lu` (0.01, or null) and `lufs_pair_flag` (diff > 1.0
  strictly, or either side undefined). Flagged pairs are listed; nothing is re-rendered or re-gained.
- **FR-014**: The section at the start bar MUST come from the song's own SMF markers as imported into the song's
  section map: the section with `startBar <= k < startBar + bars` (largest `startBar` if several); status
  `in_section`, `before_first` or `no_sections`; key fields `section_status`, `section_label` (at most 64 bytes UTF-8),
  `section_label_truncated`, `section_type`, `section_index`, `section_count`, `section_import_warnings`,
  `start_fraction` (S / L, 4 decimals; 0.0 for bar-1 starts); per pair `section_type_match`.

**Folder layout, texts and provenance (b5 §7-§9, §11; rulings §66 G4/G6/G8, §67)**

- **FR-015**: The packet folder MUST hold only `README.txt`, `sheet.csv` (sheet v2), `partA.m3u8`, `partB.m3u8`, the
  2n + m WAVs (canonical 44-byte header, no LIST/INFO chunk, copied in trial order from `staging/` in the key folder;
  every packet file then gets one shared modification time, the build's start time to the second, which is excluded
  from the byte-identity check of FR-025) and `packet-manifest.json` (file names, sizes and WAV sha256 only).
- **FR-016**: README MUST hold the three O8 lines of b5 §8 byte for byte, and one hard-stop line (rulings §66 G6): "Set
  a 60-minute timer when you start. Stop when it rings; items you have not answered count as not rated." It names no
  arm, build, lane or count of each.
- **FR-017**: The sheet MUST be b5 §9 sheet v2 (header lines `packet_id`, `provenance`, `session_start_est`,
  `pause_start_est`, `pause_end_est`, `session_end_est`, `part_b_stopped_after`; item columns
  `part,item,file_a,file_b,choice,rating,time_est,reason`), UTF-8, LF.
- **FR-017a**: The packet id MUST be `lp1-` followed by the first 16 hex characters of `mapping_sha256`; it is written
  on the sheet, in the key header and in `provenance.json`, and unblind compares it with `--packet-id`.
- **FR-018**: The key folder MUST receive `key.json` (b5 §7 fields including the Revision 2 fields, both seeds,
  `selection_sha256`, `mapping_sha256`, `limitation_sha256`, `report_table_sha256`), `build.log` (b5 §11 facts,
  append-only key=value lines) and `provenance.json` with: `label` = "exploratory listening; round8 build, not main",
  `build_branch`, `build_commit`, `bin_manifest_sha256`, the running executable's sha256, `packet_manifest_sha256`,
  `key_sha256`. The listener folder never holds any of these values.
- **FR-019**: The limitation text MUST be hashed at build time and carried by its sha256; one line with one final LF is
  the expected form (rulings §66 G8) and any other form is logged as is, not rewritten.

**Check (b5 §12; runbook step 8)**

- **FR-020**: `mg_evidence listening-check --packet DIR --key-dir DIR [--json]` MUST be read-only and verify: key
  folder outside the packet; no forbidden path; exactly the FR-015 file set; every WAV 1,984,500 frames, 44100 Hz,
  stereo, 16-bit, 7,938,044 bytes; WAV sha256 equal in manifest, key and file; codes unique and of the alphabet; part A
  side balance within 1; at most one pair per brief; every present lane covered in part B (or every song when fewer
  than 10); `mapping_sha256` recomputed from the key equal to the key header; provenance present with the label.
- **FR-021**: The check's leak scan MUST search every listener file name and every byte of every listener file (WAVs
  included) for every arm letter mapping, lane name, brief id, seed label, source path and file name, source sha256,
  build branch, build commit (full and 7-12 char prefixes), bin-manifest sha256, tool version string and section label
  from the key and provenance; strings shorter than 4 characters are reported `not_scannable` and not searched; any hit
  fails `listen.check.leak` naming the listener file and the field kind only.

**Unblind (b5 §10)**

- **FR-022**: `studio listen unblind --packet-id ID --key-dir DIR --sheet FILE --locked-sha256 H [--of-record] [--json]`
  MUST refuse a sheet whose sha256 differs from H (`listen.sheet_changed`), a limitation or report-table file whose
  sha256 differs from the key header (`listen.limitation_changed`), a packet id other than the key's
  (`listen.packet_id`), and a sheet violating the b5 §9 strict rules (choice in part B, rating in part A, unknown values
  or items, duplicates, missing provenance with filled cells; `listen.sheet`). Without `--of-record` a `synthetic-test`
  sheet is accepted and `counts.json` is labelled synthetic; with it, a non-`owner-run` sheet is refused
  (`listen.not_owner_run`). Malformed or out-of-order time stamps are counted, never refused.
- **FR-023**: Unblind MUST write only `results.csv` and `counts.json` beside the key, with the b5 §10 item 4 counts
  (including halves, `half_split`, LUFS, section, time stamp and pause counts, `limitation` copied unchanged) and the
  label "one listener's preferences (owner), exploratory; garbage screen"; no sign test, p-value, interval or pooling.
  Each `garbage` item becomes a process-defect row (lane, build of the source song from the lane's optional `build`
  config field or `unknown`, brief, seed, path, sha256, flags).

**Constraints**

- **FR-024**: The loudness measure, excerpt start, section lookup, draw and sheet parsing MUST be Qt-free (mg_core or
  the Qt-free studio command family); only the `midigenesis_ws` host loads the FluidSynth library and injects it; the
  core-only host refuses `listen.renderer_unavailable` unless `--renderer osc`.
- **FR-025**: All commands MUST be offline (no socket), cost nothing, be deterministic (byte-identical key, manifest,
  sheet and WAVs for the same inputs and seeds on Windows, Linux and macOS, LUFS compared at its stored 0.01), and
  leave MG-284, MG-632 and MG-1045 outputs byte-identical (new options default off). They send no telemetry, and the
  returned sheet, results and counts stay on the local disk (committing them to the private repo is research's step).
- **FR-026**: Tests MUST use planted synthetic fixtures made by the tests; no paid-run song, no holdout path, no
  network.

### Key Entities

- **Packet config (`lp-config.json`)**: research-committed inputs and seeds (b5 §2).
- **Draw**: part A pairs with sides and order, part B items with order, codes; `selection_sha256`, `mapping_sha256`.
- **Excerpt record**: L, start bar, S, `start_fraction`, pad, gain, RMS/peak after, flags, WAV sha256, loudness and block
  counts, section fields.
- **Key (`key.json`)**: header (seeds, methods, thresholds, text hashes, digests) plus per-item and per-pair records;
  outside the listener folder.
- **Listener manifest (`packet-manifest.json`)**: names, sizes, WAV sha256 only.
- **Provenance (`provenance.json`)**: label, branch, commit, bin-manifest sha256, executable sha256, listener manifest
  and key sha256.
- **Sheet v2, results and counts**: the owner's answers and the descriptive tallies.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (§67): on at least 3 planted pair/pool sets (including the 18-pair and 25-brief sets and a code-collision
  case), the tool's `mapping_sha256` and `selection_sha256` equal those printed by research's `draw_codes.py`, and the
  tool's codes, sides and order equal the oracle key's.
- **SC-002** (§67): the loudness measure gives -23.0 ± 0.1 LUFS on the three planted tone cases (tone, tone + silence,
  tone + -40 dBFS tail), counts 447 blocks on a 45 s excerpt, and reproduces the 44.1 kHz coefficients to 1e-12 and the
  48 kHz tables to the printed digits.
- **SC-003** (brief acceptance): the check's leak scan finds 0 forbidden strings in a correct planted packet and
  catches each of 5 planted leaks (arm mapping, seed label, build commit, version string, lane name).
- **SC-004**: every planted packet WAV is exactly 45 s (1,984,500 frames, 7,938,044 bytes) with the two fades within
  1 LSB, and non-silent, non-limited items are within 0.05 dB of -23.0 dBFS RMS.
- **SC-005**: the 27 b5 §13 acceptance tests plus the draw-oracle and provenance tests pass; two builds from the same
  config give byte-identical outputs.
- **SC-006**: all refusals named in FR-002, FR-011 and FR-022 fire on their planted cases before any output is written.

## Assumptions

- The single render path is the existing one: the MG-294 FluidSynth backend and the MG-284 oscillator behind the
  product's synth backend interface (ledger predecessors MG-1045, MG-294, MG-284; research ruling §67 correction).
- MG-1045's `kit packet` (mg_evidence, MIDI-only, X/Y labels) stays as it is. This feature reuses its key-outside rule,
  leak-scan approach and SMF metadata stripping idea, but the audio packet is a separate command family per b5 §12; the
  MG-1045 packet is not changed.
- research's `draw_codes.py` stays on research/paper as an independent oracle; product tests read only the expected
  values pinned from it (Clarifications Q3), never import or run it in CTest.
- The 15 ms fade-in length stays unverified against a primary source (rulings §66 G7, b5 §16 item 6).
- Source register: S883 upgrade and one new libebur128 entry (b43 drafts) are added by this feature at implement.
- The bin-manifest is the MG-1012 release-manifest format (`<sha256>  <size>  <path>` lines).

## Out of Scope

- Running the packet, the owner's session, the pair/pool CSVs, lane folder lists (research and lead, runbook steps 1-6).
- Any inference, ranking (MG-632 Bradley-Terry), LUFS normalisation or MG-500 alignment.
- Changes to MG-1045's `kit packet`, MG-284 or MG-632 outputs.
- Committing WAVs anywhere; anything under out/, MidiGenesis-out run folders or holdout paths.
