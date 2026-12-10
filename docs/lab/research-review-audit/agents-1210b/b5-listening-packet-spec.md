# B5: tooling specification for the owner's 60-minute blind listening packet

Draft by a research doc-only agent, 2026-12-10. Specification and engineering hand-off only. Research builds nothing
and changes no product code. Engineering places the work (Round 8 item or post-experiments sweep).

Governing text:

- `docs/lab/research-review-audit/listening-plan-owner-60min-draft.md` (the 60-minute plan).
- Protocol O amendment O4, end of `docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md`. O4 replaces
  O3 item 1. O5 item 6 keeps part A as F vs O.
- CLAUDE.md: offline default, no network; FluidSynth plus a free GM SoundFont approved by the owner (MG-294 review,
  2026-11-30); no manual DAW steps; Python only in `scripts/experiments/`, kept short; holdout paths never touched.

Status marks used below: **[exists]** means code is on main today; **[extend]** means existing code needs a small
change; **[new]** means new code.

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
3. **Seed.** One unsigned 64-bit integer, written in the rulings file and committed before the tool runs.
4. **Renderer settings.** FluidSynth library absolute path and its sha256; SoundFont absolute path; the approval
   manifest path. All local. No search and no download.

The tool re-checks every input song's sha256 before use and refuses on any mismatch (`listen.input_hash`).
The tool refuses any path that contains `holdout` (case-insensitive) in any input, output or key path
(`listen.forbidden_path`), and never lists a folder it was not given.

## 3. The seeded draw

One `RandomStream` built from the seed. Draw steps run in this fixed order, so each result is reproducible.

**Part A (20 complete F/O pairs, at most one per brief).**

1. Keep rows with `complete = yes`. Group them by `brief_id`. Sort the groups by `brief_id` (byte order).
2. For each brief with two complete rows, draw one with `below(2)` (rows sorted by seed label). A brief with one
   complete row uses it. A brief with none drops out.
3. If more than 20 briefs remain (cannot happen with 20 briefs, but the rule is fixed), draw 20 by a partial
   Fisher-Yates over the sorted list. If fewer than 20 remain, all are used and the freed time is buffer.
4. Side assignment: build a list with `floor(n/2)` "O on A" and `ceil(n/2)` "O on B", shuffle it, and assign it to
   the pairs in brief order. O is on side A in `floor(n/2)` or `ceil(n/2)` pairs, never more.
5. Presentation order: Fisher-Yates shuffle of the n pairs. Trials are numbered A01..A20 in that order.

**Part B (10 excerpts, stratified by lane).**

1. Pool: every `.mid` row of the lane indexes, minus any file whose sha256 equals a song used in part A. Duplicate
   sha256 values across lanes are kept once, under the first lane in the config order, and the duplicate is logged.
2. Lanes present = lanes with at least one pool song. Sort lanes in config order.
3. Stratum step: from each lane present, draw one song (`below(size)` over the lane's rows sorted by path).
4. If more than 10 lanes are present, the stratum step itself is cut to 10 lanes by a seeded draw (cannot happen
   with 6 lanes).
5. Fill step: the remaining 10 minus L slots are drawn uniformly without replacement from the rest of the pool
   (all lanes together, sorted by lane then path).
6. Order: Fisher-Yates shuffle of the 10. Items are numbered B01..B10.
7. If the pool has fewer than 10 songs, all are used.

The draw is written to the key before any audio is rendered. The draw never looks at song content.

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
- **Fade.** Linear fade to 0 over the last 1.000 s (44,100 frames), as in MG-284's fade loop. No fade-in.
- **Loudness** is applied after the cut and fade (section 5).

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
  it is what exists, and the renders are inspection audio only.
- **Silent excerpts are kept [extend].** MG-284 refuses silence. Here a silent excerpt (RMS at or below
  -119 dBFS) is written as silence, gain 0, flagged `silent` in the key. Silence is a real outcome for the
  garbage screen and must reach the listener. A song with no notes at all is rendered as 45 s of silence and
  flagged `no_notes`.
- **Clipping** after normalisation must be 0 (`describe().clippedSamples`); otherwise the build fails.
- **No render quality claim** is made anywhere in the packet, the key or the report.

## 6. Renderer fallback

If the FluidSynth library or the approved SoundFont is not available, the tool refuses with
`listen.renderer_unavailable`. It never falls back by itself. Research may then choose the oscillator
(`midigenesis-osc-v1`) for the **whole** packet by a dated line in the rulings file and a `--renderer osc` option.
Mixing renderers within one packet is refused (`listen.mixed_renderer`, same idea as MG-284's
`blind.mixed_instruments`).

## 7. File naming and folder layout

Codes: 6 characters from `23456789ABCDEFGHJKMNPQRSTUVWXYZ` (no 0, O, 1, I, L), drawn from the same RandomStream
after the draw, unique within the packet. A code says nothing about lane, arm or build.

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
                                                start bar, S, L, pad_seconds, gain_db, rms/peak after, flags
    build.log                                   section 11
    staging/                                    renders before copy (deleted after the build; hashes kept in the log)
```

Rules:

- The key path must not be inside the packet folder (MG-632 `pathInsideFolder` check, `listen.key_inside`).
- Renders go to `staging/` first and are copied into the packet in trial order, then every packet file gets the
  same modification time. Creation order and timestamps carry no cue.
- WAV files carry no LIST/INFO chunk and no source name.
- WAVs are never committed. After unblinding, `key.json`, `build.log` and the filled sheet are committed to the
  private MidiGenesis-out repo. Before listening, only their sha256 values go to research/paper.

## 8. README.txt (listener instructions)

Short, fixed text, about 12 lines. It says: one session, 60 minutes at most; play `partA.m3u8` in any audio player
(no DAW); for each trial listen to A then B once, replays allowed within the buffer; fill `choice` with A, B or
none; then play `partB.m3u8` and fill `rating` with usable, weak or garbage (garbage = unmusical, broken or
silent); a one-line reason is optional; write the start and end time; if time runs short, stop part B and write
the last item reached; do not open any other folder. It names no arm, build, lane or count of each.

## 9. Rating sheet (CSV)

UTF-8, LF, comma separated. Reasons are quoted with `"` and inner quotes doubled.

```
# midigenesis owner listening sheet v1
packet_id,lp1-<16 hex>
provenance,
session_start_est,
session_end_est,
part_b_stopped_after,
part,item,file_a,file_b,choice,rating,reason
A,A01,A01_K4TQ9M_A.wav,A01_K4TQ9M_B.wav,,,
...
B,B01,B01_X8RW2C.wav,,,,
...
```

- `choice` (part A only): `A`, `B` or `none`. Blank = not rated.
- `rating` (part B only): `usable`, `weak` or `garbage`. Blank = not rated.
- `reason`: optional, one line, at most 200 characters.
- `provenance`: `owner-run` when the owner filled it; `synthetic-test` for fixtures (MG-632 rule: synthetic sheets
  never count as owner listening).
- `part_b_stopped_after`: blank, or the last part B item reached when part B is cut. The cut is reported.
- The parser refuses a choice in part B, a rating in part A, unknown values, unknown or duplicate items and a
  missing provenance when any cell is filled (same error style as `pref.loop.sheet`).

## 10. Unblinding and recording

1. The owner returns `sheet.csv`. Research computes its sha256 and commits one dated line to research/paper:
   "ratings locked, sheet sha256 <h>, EST time". Nothing is unblinded before this commit.
2. Research runs `unblind` with `--sheet` and `--locked-sha256 <h>`. The tool refuses if the sheet's sha256 differs
   (`listen.sheet_changed`) or the provenance is not `owner-run` for a report of record.
3. The tool joins the sheet with the key and writes, next to the key: `results.csv` (one row per item with arm or
   lane, brief, seed, choice or rating, reason) and `counts.json`.
4. Counts reported (O4 item 5): part A: O preferred, F preferred, no preference, not rated; plus side A chosen (a
   description of position bias). Part B: usable, weak, garbage, not rated, overall and per lane. No sign test, no
   p-value, no interval, no pooling with metrics, never a primary outcome. Label: "one listener's preferences
   (owner), exploratory; garbage screen".
5. Every `garbage` item becomes a process-defect line: lane, build (frozen or v2 sha), batch, brief, seed, song path
   and sha256, flags (`silent`, `no_notes`, `pad_seconds`). It is a follow-up, not a quality estimate.
6. Research commits the counts and the defect lines to the O report. The key, log and sheet go to MidiGenesis-out.

## 11. Logs and hashes

`build.log` (append-only, one key=value line per fact) records:

- Tool binary path and sha256, its commit, and the host (studio ws host or core host).
- Renderer: FluidSynth version string, library sha256, SoundFont sha256, sample rate, gain, reverb/chorus off.
- Loudness target, peak ceiling, excerpt length, fade, short-song threshold.
- Seed; sha256 of `lp-config.json`, `pairs.csv` and every lane `index.csv`.
- The draw: per item the source path, its re-checked sha256, lane or arm, brief, seed label.
- Per item: L, start bar, S, pad seconds, gain dB, RMS and peak after, flags, WAV sha256.
- Duplicate pool songs dropped, refusals, and the final packet-manifest sha256 and key sha256.

Before listening, research commits to research/paper only: the seed, the config sha256, the packet-manifest sha256
and the key sha256. That fixes the packet without revealing it.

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

- [extend] `blind_listening`: an excerpt start offset (frames), a pad flag, and a keep-silence option. Defaults keep
  MG-284's output byte-identical.
- [new] a pure `excerptStart(Composition)` helper (L, start bar, S) over `core/time.h`.
- [new] the two-part draw (sections 3.A and 3.B) as a pure function over RandomStream, tested alone.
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

1. **Determinism.** Two builds from the same config and seed give byte-identical key, manifest, sheet and WAVs.
   A different seed changes the draw. Run on Windows, and in CI on Linux and macOS: the draw and key are identical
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
5. **Fade.** The last 44,100 frames fall linearly to 0; the last frame is 0.
6. **Loudness.** Non-silent, non-limited items have RMS within 0.05 dB of -23.0 dBFS. A planted loud transient
   triggers `peak_limited` with peak at or below -1.0 dBFS. Clipped samples 0 everywhere.
7. **Silence kept.** A planted song with notes only in its first 10% gives a silent excerpt, flagged `silent`, still
   written. A song with no notes is flagged `no_notes`.
8. **Key never inside the folder.** Key dir equal to, inside, or a case-variant path of the packet folder is
   refused (`listen.key_inside`). The packet folder holds no file whose name or content contains a source path,
   brief id, lane name, arm letter mapping or seed label (scan of every packet text file).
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

Targeted tests per cycle-time rule 2: the new `listen` tests, `^(governance|docs)\.`, and the CLI/studio suites.

## 14. Time plan (fits 60 minutes)

| Part | Items | Per item | Minutes |
|---|---|---|---|
| Set-up: open folder, read README, start player | 1 | 5 min | 5.0 |
| A. F vs O blind pairs | 20 | 45 s + 45 s + 20 s = 110 s | 36.7 |
| B. Garbage screen | 10 | 45 s + 10 s = 55 s | 9.2 |
| Buffer: replays, pauses, part A short of 20 | | | 9.1 |
| **Total** | | | **60.0** |

- Audio alone: 40 x 45 s + 10 x 45 s = 37.5 min. Rating time: 20 x 20 s + 10 x 10 s = 8.3 min.
- If part A has fewer than 20 pairs, the freed time is buffer. Part A is never extended.
- If the session runs long, part B is cut first. The owner writes the last item reached in
  `part_b_stopped_after`, and the cut is reported.
- Research prepares everything before the session: build about 10-20 min of machine time (50 whole-song renders of
  about 3 min of audio each, offline), then `listening-check`, then hashes committed. None of this is owner time.

## 15. Open points for research before the build (defaults stated, reversible)

1. Part B pool: O comparison and O-min songs excluded by default (section 2 item 2).
2. Loudness: RMS -23 dBFS with -1 dBFS peak ceiling (existing code), not LUFS.
3. Short material: pad with silence, never shift the start (section 4).
4. Renderer: FluidSynth with FluidR3_GM; oscillator only by a dated ruling for the whole packet.
