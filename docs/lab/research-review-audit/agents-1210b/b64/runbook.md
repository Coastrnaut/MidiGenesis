# B64: operator runbook for the LP1 blind listening packet

Draft by a research doc-only agent, 2026-12-10. Doc-only. No build, binary, token or paid call was used. No song,
index, result or analysis output was opened. Outcome-blind.

What this is: the steps research follows to build the owner's one blind listening packet (LP1) once lane O has
ended, hand it to the owner, and record the answers. It adds no rule. Where the governing texts leave a choice open,
the step says so and section 10 lists it for a ruling.

Governing texts (read-only here):

- Spec of record: `agents-1210b/b5-listening-packet-spec.md` **Revision 2** (b5 below). b36 is merged into it.
- Protocol O amendments O4 and O8, end of `docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`.
- Rulings `docs/lab/research-review-audit/rulings-2026-12-10.md` §34 (b5 defaults, O-d, O-h seeds), §44 (second seed's
  scope), §50 (BS.1770 primary check done).
- Literature and checks: `agents-1210b/b25-listening-literature.md`, `agents-1210b/b36-listening-spec-o8-delta.md`,
  `agents-1210b/b43-bs1770-primary-check.md`.
- Owner limit: "for listening, i dont wanna spend more than 1 hour listening to songs" (PM session, ~10:59 EST,
  relayed in O4). Approved as limited evidence: "Yes, limited evidence" (research session, 11:01 EST).

Files in this folder:

- `runbook.md` (this file).
- `draw_codes.py`: the draw and the blind codes from two CSV files of song ids. Standard library, `python -I -B`.
  Writes only the draw key, to a path outside the packet folder. Opens no song.
- `test_draw_codes.py`: 20 tests on synthetic CSVs made in a temporary folder.

## 1. Before you start (all must hold)

1. Lane O has ended: its END line is in the O run log, and research's verdict that its last evidence line has ended is
   recorded. Do not start while any O song is running.
2. No quiet window is running (E06/E29/E41/E46/E49). LP1 work is offline and costs 0 USD, but it is never run inside
   the quiet window (b5 §12).
3. The O primary and its analysis rules are already fixed (§34, O7). Building `pairs.csv` shows each pair's rc, which is
   the O completion outcome. That is allowed only after O's END, under the fixed rules.
4. The packet tool exists: `studio listen packet`, `studio listen unblind` and `mg_evidence listening-check` (b5 §12),
   built on a Round 8 branch or in the post-experiments sweep, with the copied-out binary's sha256 recorded. **On
   2026-12-10 none of the three exists on main** (no `listen packet`, no BS.1770 function; checked by source search).
   Steps 7-9 and 13 wait for it. Steps 1-6 can run before it. See gap G1.
5. The binary you run is a copy taken out of its build tree. Never the frozen bin-root, the reserve build, the freeze
   worktree, a gate worktree or an active slot build.
6. Holdout rule: never open, list, search or name any path that contains "holdout". `draw_codes.py` and the packet tool
   both refuse such a path. Any search under `C:/GIT/MidiGenesis-out` prunes `out/r6-holdout` first.

## 2. Who may see what

| Person | Sees | Never sees before the sheet is locked |
|---|---|---|
| Operator (research) | Run logs (rc lines), index path and sha256 columns, the two CSVs, hashes printed by the tools | Song content, excerpts, `draw-key.json`, `key.json`, `build.log` per-item lines |
| Owner (listener) | The packet folder only | Anything under `C:/GIT/MidiGenesis-out/listening/` |

The operator never opens a WAV, never plays an excerpt and never reads the key. Tools print counts and hashes only.
`draw_codes.py` prints no code, brief or path (test `test_stdout_has_no_mapping`).

## 3. Folders

| Path | What | Committed? |
|---|---|---|
| `docs/lab/research-review-audit/lp1/` on research/paper (proposed) | `pairs.csv`, `pool.csv`, `lp-config.json`, `limitation.txt`, `report-table.md` | Yes, before the build |
| `C:/GIT/MidiGenesis-out/listening/LP1/draw/draw-key.json` | Draw key from `draw_codes.py` | Only its sha256 before listening |
| `C:/GIT/MidiGenesis-out/listening/LP1/` | `key.json`, `build.log`, `staging/` (packet tool, b5 §7) | Only sha256 values before listening; files to MidiGenesis-out after unblinding |
| `C:/GIT/MidiGenesis-listening/LP1/packet/` | The only folder the owner opens | Never (WAVs are never committed) |

Neither root is under `out/`, a run folder, a slot, a gate worktree or the bin-root (b5 §7).

## 4. Steps

### Step 1. Confirm the start conditions

Check section 1 items 1-6. Write one dated line in the research session's notes: O END time (EST), no quiet window
active, binary path and sha256 (or "tool not built yet; steps 1-6 only").

### Step 2. Build `pairs.csv` (part A input, b5 §2 item 1)

- One row per intended F/O pair: 20 briefs x seed labels 4 and 5 = 40 rows. `pair_id` 1-40 in the fixed brief order,
  seed 4 before seed 5 (§34 O-f numbering).
- Columns, in this order: `pair_id,brief_id,seed_label,f_file,f_sha256,f_rc,o_file,o_sha256,o_rc,complete`.
- F side: M3's per-song lines in `M3-run.log` (rc) and the M3 index (path and sha256 columns only).
  O side: the O run log's per-song lines and the O comparison folders' index files, same columns only.
- `complete` = `yes` only when both rc are 0, both songs were committed and both are indexed `.mid` files (§34 O-d).
  Otherwise `no` and the row stays in the file.
- Paths are absolute, under `C:/GIT/MidiGenesis-out/midi/`. Do not open any song, plan or result file.
- UTF-8, LF line ends, header row first. `draw_codes.py` refuses a `complete=yes` row whose rc is not 0, whose file is
  not `.mid` or whose sha256 is not 64 lower-case hex digits, and any duplicate brief/seed (exit 5).

### Step 3. Build `pool.csv` (part B input, b5 §2 item 2)

- Columns: `lane,file,sha256`. One row per indexed song. Rows that are not `.mid` may stay; the script skips and
  counts them.
- Lanes, in this config order: `M`, `T1`, `T1b`, `T2`, `RR`, `O-prod`. Only the index files' `file`/`path` and
  `sha256` columns are copied.
- Leave out O comparison songs and O-min songs (§34: "Part B's pool leaves out O comparison and O-min songs"). A row
  with any lane name not in `--lanes` makes the script refuse (exit 5), so an `O-min` row cannot slip in.
- Do not remove part A songs by hand. The script removes every song drawn into part A by sha256 (b5 §3 part B step 1).
- Which folders make up each lane is a gap for lane M and for RR/O-prod (gap G2). Use the lead's run records; write the
  folder list in a dated line before step 6.

### Step 4. Re-hash the inputs (hash only)

Run b56's checker on every line named in the two CSVs, below normal priority:

```
cmd //c "start /belownormal /wait /b python -I -B C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/research-review-audit/agents-1210b/b56/verify_index_hashes.py C:/GIT/MidiGenesis-out midi/M3 <O folders> <part B lane folders>"
```

Required: exit 0, no fault row. Any fault stops the runbook. The packet tool re-checks every sha256 again at build time
(`listen.input_hash`).

### Step 5. Write and commit the fixed texts (O8 item 6, b5 §2 item 5)

1. `limitation.txt`: O8 item 6's wording byte for byte, one line, UTF-8, ending in one LF:

   ```
   One listener (the owner), blind, 45 s excerpts, counts only, no inference; not evidence about other listeners. The listener designed the system and knows that two builds are compared.
   ```

2. `report-table.md`: the empty report table, filled only after unblinding. Proposed content:

   | Part | Row | Count |
   |---|---|---|
   | A (F vs O pairs, n = …) | O preferred / F preferred / no preference / not rated | … |
   | A | side A chosen (position description) | … |
   | A first half (A01-A10) | O / F / none / not rated / side A | … |
   | A second half (A11-A20) | O / F / none / not rated / side A | … |
   | A | pairs flagged > 1 LU (BS.1770, logged only) | … |
   | A | pairs whose two starts fall in the same section type / pairs known | … |
   | B (garbage screen, n = …) | usable / weak / garbage / not rated, overall | … |
   | B | the same, per lane | … |
   | Session | minutes (start to end), pause minutes, part B stopped after | … |

   Label under the table: "one listener's preferences (owner), exploratory; garbage screen". No test, no p-value, no
   interval, never pooled with metrics, never a primary outcome (O4 item 5, b5 §10 item 4).

3. `lp-config.json` (b5 §2): `pairs` and the lane list (or `pool.csv`, see gap G5), `draw_seed` 20261210,
   `order_seed` 20261211, the FluidSynth library path and sha256, the SoundFont path, the approval manifest path,
   `limitation_text_file`, `report_table_file`.
4. Commit the five files to research/paper in one commit (through the research session, per CLAUDE.md). Record each
   sha256. This commit must be earlier than `session_start_est` (b5 §10 step 1).

### Step 6. Run the draw (this folder's script)

```
python -I -B C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/research-review-audit/agents-1210b/b64/draw_codes.py \
  --pairs <lp1>/pairs.csv --pool <lp1>/pool.csv \
  --key C:/GIT/MidiGenesis-out/listening/LP1/draw/draw-key.json \
  --packet-dir C:/GIT/MidiGenesis-listening/LP1/packet \
  --lanes M,T1,T1b,T2,RR,O-prod
```

- Seeds default to `--draw-seed 20261210` and `--order-seed 20261211` (§34 O-h, §44). Do not pass other values.
- It refuses (exit 7) if the key would be inside the packet folder, if the key file already exists (never
  overwritten), or if any path contains "holdout".
- Stdout: the two seeds, both CSV sha256 values, `part_a_n`, `o_on_side_a`, `part_b_n`, lanes present, duplicates
  dropped, `selection_sha256`, `mapping_sha256`, `key_sha256`. Copy these lines to the notes. Do not open the key.
- Expected with a full lane O: `part_a_n` = number of briefs with at least one complete pair (at most 20);
  `o_on_side_a` = floor(n/2); `part_b_n` = 10 unless the pool is smaller.
- Run it twice to two different key paths and check that `key_sha256` is the same. It must be.

### Step 7. Build the packet (packet tool, b5 §12; waits for gap G1)

```
studio listen packet --config <lp1>/lp-config.json --packet C:/GIT/MidiGenesis-listening/LP1/packet \
  --key-dir C:/GIT/MidiGenesis-out/listening/LP1 --renderer fluidsynth --json
```

Run below normal priority, offline. The tool does, in order: draw (two streams), excerpt, render, fades, RMS
matching, 16-bit encode, LUFS log, names, README, sheet, manifest, `build.log`. The settings it must use are in
section 5. If it refuses `listen.renderer_unavailable`, stop. Never switch to the oscillator without a dated ruling for
the whole packet (b5 §6).

### Step 8. Check the packet

```
mg_evidence listening-check --packet C:/GIT/MidiGenesis-listening/LP1/packet --key-dir C:/GIT/MidiGenesis-out/listening/LP1
```

Required: exit 0. It checks key outside, no forbidden path, every WAV exactly 45 s, 44100 Hz, stereo, 16-bit and the
same size, hashes against manifest and key, no key field in any packet name, unique codes, side balance within 1, at
most one pair per brief, every lane present covered (b5 §12).

Also check by hand from the folder listing (names and sizes only, no playback): file count as in section 8, every WAV
7,938,044 bytes, all WAVs with one modification time.

### Step 9. Cross-check the tool's draw against `draw-key.json` (blind)

Both keys must give the same `mapping_sha256`: sha256 of the sorted lines `<packet file name><TAB><source sha256>`,
LF-joined with a final LF, over all 2n + m WAVs. Compute it from the tool's `key.json` with a one-off script that
prints only the hash (the key field names are not pinned in b5, gap G4). Compare with step 6's printed value.

- Equal: the songs, sides, order and codes match the pinned algorithm. Continue.
- Different: stop. Do not hand the folder over. Report to the PM; the tool or the script differs from section 6.

### Step 10. Commit the pre-listening hashes (b5 §11)

One commit to research/paper with only: both seeds, the sha256 of `lp-config.json`, `pairs.csv`, `pool.csv`,
`limitation.txt`, `report-table.md`, `draw-key.json`, `key.json`, the packet manifest, and `selection_sha256` and
`mapping_sha256`. Nothing that names a code, side or song. Note the commit time (EST).

### Step 11. Hand over

Tell the owner the folder path `C:/GIT/MidiGenesis-listening/LP1/packet/` and nothing about arms, builds, lanes,
counts or the draw. Say: "open only this folder; do not open MidiGenesis-out/listening". Exact files: section 8.

### Step 12. The session (owner)

The owner follows README.txt. Timing: section 7. The operator does not sit in, does not play anything and does not
answer questions about content. If the owner asks which side is which, the answer is "the key stays closed until the
sheet is returned".

### Step 13. Lock, unblind, record (b5 §10)

1. Owner returns `sheet.csv`. Compute its sha256. Commit one dated line: "ratings locked, sheet sha256 <h>, <EST
   time>; texts commit <sha> is earlier than session_start_est: yes/no". Nothing is unblinded before this commit.
2. `studio listen unblind --packet-id <id> --key-dir C:/GIT/MidiGenesis-out/listening/LP1 --sheet <sheet.csv>
   --locked-sha256 <h> --json`. It refuses a changed sheet, a non-owner-run provenance and a changed limitation or
   report-table file.
3. Fill `report-table.md`'s counts from `counts.json` only. Every `garbage` item becomes a process-defect line (lane,
   build, batch, brief, seed, path, sha256, flags), a follow-up, not a quality estimate.
4. Commit the counts and defect lines to the O report on research/paper. `key.json`, `build.log`, `draw-key.json` and
   the sheet go to the private MidiGenesis-out repo. WAVs are never committed.

## 5. Rendering and loudness settings (b5 §4-§5, MG-294 backend)

| Setting | Value | Source |
|---|---|---|
| Renderer | FluidSynth 2.x through `FluidSynthBackend` (MG-294), library loaded by absolute path, no search, no download | b5 §5, §1 |
| SoundFont | FluidR3_GM.sf2, 148,398,306 bytes, sha256 `74594e8f4250680adf590507a306655a299935343583256f3b722c48a1bc1cb0`, approved by sha256 in the manifest | b5 §1, §5; review register row 15 |
| `synth.sample-rate` | 44100 | `src/export/fluidsynth.cpp` openSession |
| `synth.gain` | 0.6 | same |
| `synth.reverb.active` / `synth.chorus.active` | 0 / 0 | same |
| `synth.cpu-cores` | 1 | same |
| `synth.polyphony` | 256 | same |
| Channels | stereo | b5 §5.2 item 1 |
| Programs | each song keeps its own; no MG-500 A/B alignment | b5 §5, §34 |
| Render span | whole song from tick 0 plus 1 s tail; excerpt cut from that buffer | b5 §4 |
| Excerpt | 45 s from the first bar line at or after 0.30 x L (L = last note end); bar 1 if L < 60 s; 1,984,500 frames | b5 §4, O4 item 2 |
| Short material | padded with digital silence; start never moved earlier; `pad_seconds` in the key | b5 §4, §34 |
| Fade-in | linear, 662 frames (15 ms); frame 0 is 0 | O8 item 1, b5 §4 (length still unverified, b5 §16 item 6) |
| Fade-out | linear, last 44,100 frames (1 s); last frame is 0 | O4 item 2, b5 §4 |
| Step order | cut, fade-in, fade-out, RMS gain with peak ceiling, 16-bit encode, LUFS measurement | b5 §4 |
| **Loudness matching** | **RMS** over the whole faded excerpt to **-23.0 dBFS**, **-1.0 dBFS** peak ceiling; `peak_limited` flag when the ceiling binds | b5 §5, §34 |
| Silence | RMS at or below -119 dBFS kept as silence, gain 0, flag `silent`; no notes: flag `no_notes` | b5 §5 |
| Clipping | 0 clipped samples, else the build fails | b5 §5 |
| **LUFS** | ITU-R BS.1770-5 integrated, measured on the final 16-bit excerpt, **logged only**; pairs with \|diff\| > 1.0 LU flagged and listed; never re-matched, never re-gained | O8 item 2, b5 §5.1, §44, §50 |
| LUFS details | K-weighting derived at 44100 Hz (b5 §5.3 coefficients, logged to 17 digits), 400 ms blocks, 75% overlap, abs gate -70, rel gate -10 LU; 447 blocks per excerpt; key stores 0.01 rounding | b5 §5.2-§5.4 |
| WAV | 16-bit PCM, 7,938,044 bytes, no LIST/INFO chunk, one shared modification time | b5 §4, §7 |

No render quality claim is made anywhere (b5 §5). If the renderer is missing the tool refuses; there is no silent
fallback.

## 6. The draw and coding, as `draw_codes.py` pins it

b5 §3 and §7 fix the steps. Four details are not spelt out there; the script fixes them as below (gap G3). The
packet tool must do the same, or step 9 fails.

Random numbers: `mg::RandomStream` (xoshiro256** seeded through SplitMix64), copied exactly. `below(n)` uses rejection
with threshold `2^64 mod n`. A full shuffle is `RandomStream::shuffle` (for i from len down to 2: j = below(i), swap
i-1 and j). A partial draw of k from a list is forward partial Fisher-Yates: for i = 0..k-1, j = i + below(len - i),
swap i and j; keep the first k. The test checks the generator against the published SplitMix64 and xoshiro256**
reference values.

Draw stream (seed 20261210), in this order:

1. Part A: complete rows grouped by `brief_id`, briefs in byte order. For each brief with two complete rows (sorted by
   seed label), `below(2)` picks one. A brief with one uses it.
2. If more than 20 briefs remain: partial draw of 20, then re-sort by `brief_id`.
3. Part B pool: lanes in config order; within a lane, rows by path in byte order; skip non-`.mid` rows; drop songs
   drawn in part A (either side, by sha256); a sha256 seen before is dropped and logged (kept under the first lane).
4. If more than 10 lanes are present: partial draw of 10 lanes, kept in config order (cannot happen with 6 lanes).
5. Stratum: for each present lane in config order, `below(size)` picks one song.
6. Fill: the rest of the pool (lanes in config order, then path) gives `10 - L` songs by partial draw. Pool under 10:
   all songs are used.

Order stream (seed 20261211), in this order:

7. Sides: list of floor(n/2) "O on A" then ceil(n/2) "O on B", shuffled, assigned to the part A pairs in brief order.
8. Part A presentation: the (pair, side) list in brief order, shuffled; trials A01..An.
9. Part B presentation: the stratum picks (lane order) followed by the fill picks (draw order), shuffled; items
   B01..Bm.
10. Codes: A01..An first, then B01..Bm. Each code is 6 characters, each `ALPHABET[below(31)]` with ALPHABET
    `23456789ABCDEFGHJKMNPQRSTUVWXYZ`. A code already used is redrawn whole. One code per part A trial (both sides
    share it: `A07_K4TQ9M_A.wav`, `A07_K4TQ9M_B.wav`) and one per part B item (`B03_X8RW2C.wav`).

Hash fields: `selection_sha256` covers only which songs were drawn (it must not change when the order seed changes);
`mapping_sha256` covers file name to source song (step 9).

## 7. Timing budget (proof of at most 60 minutes)

Owner time only. Build time is research's machine time and is not part of the 60 minutes.

| Block | Clock (mm:ss from start) | Items | Per item | Minutes |
|---|---|---|---|---|
| Set-up: open folder, read README, start player | 00:00-05:00 | 1 | 5 min | 5.00 |
| Part A, F vs O pairs | 05:00-43:20 | 20 | 45 s + 45 s + 20 s rating + 5 s stamp = 115 s | 38.33 |
| Pause (O8 item 5) | 43:20-45:20 | 1 | planned 2 min (at least 1) | 2.00 |
| Part B, garbage screen | 45:20-55:20 | 10 | 45 s + 10 s rating + 5 s stamp = 60 s | 10.00 |
| Buffer: replays | 55:20-60:00 | | | 4.67 |
| **Total** | | | | **60.00** |

Arithmetic: 20 x 115 s = 2,300 s = 38.33 min; 10 x 60 s = 600 s = 10.00 min; 5.00 + 38.33 + 2.00 + 10.00 = 55.33 min;
buffer = 60.00 - 55.33 = 4.67 min. Audio alone is 50 x 45 s = 37.5 min; fades do not change length. The buffer allows
about six replays of a 45 s excerpt.

Rules that keep the total at or under 60 minutes:

- Fewer than 20 pairs: each missing pair adds 115 s of buffer. Part A is never extended.
- Running long: part B is cut first. The owner writes the last item reached in `part_b_stopped_after`. The pause stays
  at 1 minute or more.
- The owner sets a 60-minute timer at session start and stops when it rings, wherever they are. Unanswered items count
  "not rated". (This hard stop is a proposed default; gap G6.)
- Checkpoint for the owner (proposed, in the README only if ruled): if part A is not finished by 48:00, skip the
  pause's second minute and go to part B at once.

## 8. Exact files the owner receives

One folder: `C:/GIT/MidiGenesis-listening/LP1/packet/`. With n = 20 pairs and 10 part B items it holds 55 files:

| File | Count | Content |
|---|---|---|
| `README.txt` | 1 | About 15 lines (b5 §8), including the three O8 lines byte for byte; no arm, build, lane or count words |
| `sheet.csv` | 1 | Blank sheet v2 (b5 §9): header block (`packet_id`, `provenance`, `session_start_est`, `pause_start_est`, `pause_end_est`, `session_end_est`, `part_b_stopped_after`), then one row per item with `choice`, `rating`, `time_est`, `reason` |
| `partA.m3u8` | 1 | A01_A, A01_B, A02_A, ... in trial order |
| `partB.m3u8` | 1 | B01 .. B10 in order |
| `A01_<code>_A.wav` ... `A20_<code>_B.wav` | 40 | 45 s, 44.1 kHz, stereo, 16-bit, 7,938,044 bytes each |
| `B01_<code>.wav` ... `B10_<code>.wav` | 10 | same format and size |
| `packet-manifest.json` | 1 | file names, sizes and WAV sha256 only |

Total WAV data: 50 x 7,938,044 = 396,902,200 bytes (about 379 MiB). With n pairs and m part B items: 2n + m WAVs and
2n + m + 5 files. The owner returns one file: the filled `sheet.csv`. The owner never receives the key, the draw key,
`build.log`, the CSVs or any song path.

## 9. Stop rules

Stop and report to the PM, without handing anything over, if any of these happens: lane O not ended; a quiet window
running; `verify_index_hashes.py` reports a fault; `draw_codes.py` exits non-zero; the two draw runs differ; the packet
tool refuses (`listen.input_hash`, `listen.forbidden_path`, `listen.key_inside`, `listen.renderer_unavailable`,
`listen.mixed_renderer`) or reports clipping; `listening-check` fails; the step 9 digests differ; the texts commit is
not earlier than the session.

## 10. Spec gaps that need a ruling

- **G1, the packet tool does not exist yet.** b5 §12 places `studio listen packet`/`unblind` and
  `mg_evidence listening-check` as a Round 8 item or a sweep item; none is on main today and no MG id is named. Steps
  7-9 and 13 cannot run until it is built and copied out. Needed: the MG id and its place in the Round 8 order, or a
  ruling that the listening waits for it. An interim route (FluidSynth command line plus Python cut, fade and RMS
  code) is not proposed: it would be new non-experiment Python and a second renderer path, against CLAUDE.md and b5 §6.
- **G2, lane folders.** b5 §2 names lanes M, T1, T1b, T2, RR, O-prod but not their folders. Open: (a) whether lane M is
  every `midi/M*` batch on the frozen build (M0, M1, M1c-1..10, M2, M3, M4, M5a, M6a) or only batches after RC1
  (the 60-minute plan says "paid lanes after RC1"); (b) whether undrawn M3 songs (F arm) stay in lane M (b5's rule
  keeps them; only drawn part A songs leave); (c) T1 = `T1-s2` + `T1-s3`, T1b = `T1b-L1`, T2 = `T2` including the
  "-a2" folders, and the RR and O-prod folder names. Proposed default: all frozen-build M batches, undrawn M3 songs
  kept, folders from the lead's run records, all listed in a dated line before step 6.
- **G3, four draw details b5 leaves open** (section 6): the partial Fisher-Yates variant; the list order before each
  shuffle (pairs in brief order; part B stratum picks then fill picks); the order-stream call order (sides, part A
  order, part B order, then codes, part A before part B); and redrawing a whole code on a collision. Needed: a ruling
  that adopts section 6 as b5 Revision 3 text, so the packet tool implements the same and step 9 can pass.
- **G4, key field names.** b5 §7 lists key content but not the JSON field names for the packet file name and source
  sha256 per side. Needed for step 9's digest. Proposed: the tool also prints `mapping_sha256` as defined in section 6.
- **G5, part B input form.** b5 §2 has the tool read lane `index.csv` files itself; this runbook adds a flat
  `pool.csv` for the script. Both must give the same rows. Proposed: the tool accepts `pool.csv` too, or research
  builds `pool.csv` from exactly the index files named in `lp-config.json` and logs both hashes.
- **G6, a hard stop at 60:00.** b5 §14 cuts part B first but has no rule if part A itself runs past 60 minutes.
  Proposed: a timer and a hard stop, unanswered items "not rated", stated in the README. The README's text is fixed
  in b5 §8, so adding a line needs a ruling (test 26 checks the three O8 lines, not the rest).
- **G7, the 15 ms fade-in length** is still unverified against a primary source (b5 §16 item 6). Known; no new action
  unless research wants a source before the build.
- **G8, `limitation.txt` bytes.** O8 says "byte for byte" but not the line ending. Proposed: one line, UTF-8, one final
  LF, as in step 5.
