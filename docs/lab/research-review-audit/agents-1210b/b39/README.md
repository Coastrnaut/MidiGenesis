# b39: protocol O analysis script (pre-specified, tested on synthetic fixtures only)

MIDI lane exploratory comparison O, not RC1, not evidence of record. Written 2026-12-10 before any O or O-min song
exists, and outcome-blind: no MidiGenesis-out file, run log, wire log or result.json was opened. Field layout was taken
from source only, with `git show 65bcd68d7:tests/tools/real_validation.cpp` (`cmdAiSong` from :3167; `wireSummary`
:640, `wireLogTotals` :667, the wire dispatch/result lines :545-625, `SongKeeper` :959, `compositionCounts` :2893,
the plan passes :3440-3510, final block :3712-3727), `src/midi/smf.cpp` (meta events written, :340-375),
`src/orchestration/llm_song_plan.cpp` (status names :246, provenance :270) and `src/qt/llm.cpp` (transport failure kinds
:384-405), all at 65bcd68d7 (one commit on a5e6992e2; rulings 47: no change).

## Files

- `o_analysis.py`: the analysis (Python standard library, `python -I -B`).
- `make_fixtures.py`: writes a synthetic F/O/O-min tree (result.json, wire.jsonl, kept .mid with index.csv, rc, reasons
  and order files) with planted values. Its docstring lists every planted case.
- `test_o_analysis.py`: the rulings 36 goldens first, then the synthetic tree against the planted answers.

sha256 at writing: o_analysis.py 3b0d33a0a03c3c884e9c17cd1f3eaac19d6d0a01baef38694312b3c780da3ee2;
make_fixtures.py dd8e1c5acf81e6fee738d148d962729ef30bdf998ad8db2db86d1e39a842beca;
test_o_analysis.py c39ac7de50134dff4fbf4d98194befa7f2449404922f87bd6b8eb3101c4b4fec.

## Rules implemented, with sources

- **Unit and order** (§5 Order, O5 item 2, §34 O-f, §43 Counts): pairs 1-40 in the file order of m-batch-briefs-v1
  (76e4d18c…, brief list from b12), seed 4 then 5; odd pairs run O first, even pairs O-min first. The script generates
  the 80 order rows and checks their LF sha256 against 6411c6e3…ef80 (§43); `--order` checks the lead's file
  (comments dropped, CRLF normalised).
- **Arms and settings** (§5, O6, §39, §42, §43 items 1-2, §47): F = M3 (no new spend); O = v2 65bcd68d7 with
  `--role-max-tokens 4096 --session-output-tokens 65536 --role-tool-turns 32 --aisong-repairs 5`; O-min = T0
  (`role_tools "off"`, `role_tool_turns 0` as recorded, same other preset values). All arms: `max_tokens` 8192 (plan
  limit unchanged, §43 item 2), effort high, seed and `brief.id` as the pair, `brief.duration_seconds` 180. A result
  whose recorded settings differ is missing ("configuration does not match"). F is checked only on max_tokens, effort,
  seed, the absence of role_tools/aisong_repairs, and `brief.id` when present.
- **Attempts** (G2, §32, §43 item 7): folder, then `<folder>-a2`..`-a9`; the cell is its last attempt that reached the
  model (`wire_log_totals` input + output tokens > 0). Earlier attempts' 0-token dispatch worst cases are booked not
  billed (G5). A cell with no attempt that reached the model is missing (covers O-c for F; §34 O-c found none).
- **Complete** (§5, O-d): rc 0 AND `final.committed` true AND the .mid is listed in its run's `index.csv`
  (`<songs root>/<final.songs_folder>/index.csv`, row kind midi, unit = brief, seed) and its sha256 re-checks.
- **Not complete, as outcomes** (O1, O-b): plan refused (`plan.status` refused); plan provider max-tokens stop
  (`provider_failed` with `failure_code` provider.max_tokens or response.truncated, b6 §7); transport failure after
  tokens (last non-truncation wire failure of kind overloaded, server_error, timeout, network or rate_limited); other
  (rc, committed and index state printed).
- **Operational, out of the primary** (G4, §33, O-e): an in-song cap stop (`refused_by_cap` > 0) or an in-song key
  refusal after tokens (billing message or `spend_limit`), when the song is not complete. Cells with no folder are
  missing with the reason from `--reasons` (`arm|pair|reason`, written from the driver log: "cap priority for O"
  (§43 item 8), "credit: yielded to registered lines", key-5 dry, time stop).
- **Contrasts** (§5 primary, O5 item 3, O7, §36): O minus F (primary) and O minus O-min (separate, never pooled), over
  pairs whose two cells are analysable and not operational. 2x2 cells e, f, g, h as Newcombe (first = O). 90% interval
  by true method 10 (phi numerator max(eh - fg - n/2, 0) when eh > fg; phi 0 when a margin product is 0; negative phi
  as computed; z 1.644854) with method 8 beside it. Sensitivity rows: O-b (pairs where either side ended in a
  transport failure left out) and G4 (in-song operational cells counted not complete). Missing pairs listed with
  each side's reason.
- **Secondaries, descriptive** (§2 guards, §5, O1, O3 items 2-3, b4 O-T3..O-T7): per arm attempts, missing,
  operational, complete, plan refused, plan max-tokens stops (O1), transport failures, repairs (`repair_passes_used`
  and provenance `repairTurns`), plan reason codes sent for repair, tool calls, plan output tokens (median, max,
  >= 8192), loop_limit / truncated / budget.tokens counts, approval refusals, form guard, billed USD mean/max/sum,
  booked not billed, wall time; F failures completed by O; metric profile (median O - F per metric over complete
  pairs, with the count of metrics looked at); O-min completion by position within the pair.
- **Form guard** (§34 O-g ruling, b12 table): complete songs only. Sections = `final.sections`, counted against the
  brief's range (pop-1 8-9, latin-1 5-6, jazz-1 3-4, chiptune-1 4 or more, gospel-1 4-5). Length from the kept .mid to
  the last note end through the tempo map, within 144-216 s. Key, tempo and metre from the .mid's tick-0 meta events
  (key signature, or the `mg:key` text for modes), exact; trap-1 is 4/4. A missing event means the V3 default (C major,
  120, 4/4; smf.cpp :361-377).
- **Labels** (§5 Labels, O6 item 4, §42): O "optimised build v2 65bcd68d7, MIDI lane exploratory comparison O; not
  RC1, not evidence of record"; O-min "exploratory tools-off pilot on development briefs; not RC1, not confirmatory".
- Output is deterministic (sorted JSON keys, no timestamps, roots by basename only).

## Run on the real folders later (only after O's last song has ended; no interim look)

```
python -I -B o_analysis.py --f-root <MidiGenesis-out/midi/M3> --f-songs-root <M3 songs root> \
    --o-root <MidiGenesis-out/midi/O> --o-songs-root <O songs root> --rc <rc file> --reasons <reasons file> \
    --order <O order file> --md o-analysis.md --json o-analysis.json \
    [--f-pattern "{brief}-s{seed}"] [--o-pattern "p{pair:02d}_{brief}_s{seed}_{arm}"]
```

Check first that the printed order sha256s equal 6411c6e3…ef80, and run `python -I -B test_o_analysis.py` again on the
same machine. The rc file has one `attempt-folder|rc` line per used attempt (F from M3-run.log's per-brief lines,
O/O-min from the O driver log); a missing line falls back to the rc derived from result.json, and every mismatch is
listed.

## Points for a research ruling before the real run is read

1. **F folder name.** M3's per-song folder naming is not in any source read here (it is set by the driver mrun.sh,
   not opened). The default `{brief}-s{seed}` follows the M1c-3 names in b23. The lead confirms it, or `--f-pattern`
   is set, before the run is read. Same for O: W32's `p<NN>` is read as two-digit zero-padded (`p01`), arm tokens `O`
   and `Omin`.
2. **rc is not in result.json** (cmdAiSong writes no exit code). The rule "rc 0" therefore needs the run logs. The
   derived fallback (final block, generation status not failed, no wire halt, no preset change, keep-copy verified)
   reproduces cmdAiSong's return paths but cannot see a process killed after result.json.
3. **Validator pass and lock violations** (§2 guards) are not recorded in aisong's result.json at 65bcd68d7. They are
   reported as "not recorded"; approval refusals are shown separately and are not called lock violations.
4. **Repairs.** `repair_passes_used` counts only the extra repairs beyond the built-in one (kind `extra_repair`);
   provenance `repairTurns` is shown beside it for all repairs. "Repairs used per O song" is read as the first;
   a ruling may pick the second.
5. **Direction of the O-min contrast.** O5 says "O vs O-min" without a sign. The script reports O minus O-min.
6. **Tempo "exact".** A .mid stores whole microseconds per quarter, so 74 BPM reads 73.99998; the match tolerance is
   0.01 BPM. Key and metre are compared exactly at tick 0 (gospel-1's modulation is not checked, per b12 §5).
7. **Sections source.** `final.sections` (the committed composition) is used, not `plan.sections` (the plan draft).
8. **Plan output tokens** are provenance totals over the plan's passes, so ">= 8192" counts long plans, not stops;
   stops are the separate O1 row.

## Test output (synthetic data only), `python -I -B test_o_analysis.py`, 2026-12-10

Fixture plan in make_fixtures.py's docstring. Expected F vs O cells 25, 8, 3, 1 (n 37); O vs O-min 25, 7, 1, 3 (n 36).

```
PASS (20,12,2,16) 95% method 10 = 0.056156 to 0.329207
PASS (20,12,2,16) 95% method 8 = 0.061805 to 0.324162
PASS (35, 14, 0, 1) 95% method 8 (0.1573, 0.4149), method 10 (0.1461, 0.4175)
PASS (1, 98, 0, 1) 95% method 8 (0.9174, 0.9916), method 10 (0.9171, 0.9916)
PASS (27, 0, 0, 27) 95% method 8 (0.0, 0.0), method 10 (-0.0351, 0.0351)
PASS (54, 0, 0, 0) 95% method 8 (-0.0664, 0.0664), method 10 (-0.0664, 0.0664)
PASS (0, 30, 0, 0) 95% method 8 (0.8395, 1.0), method 10 (0.8395, 1.0)
PASS (2, 97, 1, 0) 95% method 8 (0.8721, 0.9854), method 10 (0.8721, 0.9854)
PASS (36, 12, 2, 0) 95% method 8 (0.0569, 0.3404), method 10 (0.0569, 0.3404)
PASS (18, 12, 2, 18) 95% method 8 (0.0618, 0.3239), method 10 (0.0562, 0.329)
PASS (36, 14, 0, 0) 95% method 8 (0.1528, 0.4167), method 10 (0.1528, 0.4167)
PASS (18, 14, 0, 18) 95% method 8 (0.1504, 0.391), method 10 (0.1441, 0.3963)
PASS (0, 29, 1, 0) 95% method 8 (0.6666, 0.9882), method 10 (0.6666, 0.9882)
PASS (2, 98, 0, 0) 95% method 8 (0.9178, 0.9945), method 10 (0.9178, 0.9945)
PASS (53, 0, 0, 1) 95% method 8 (-0.064, 0.064), method 10 (-0.0729, 0.0729)
PASS (30, 0, 0, 24) 95% method 8 (-0.0074, 0.0074), method 10 (-0.0358, 0.0358)
PASS (29, 0, 0, 25) 95% method 8 (-0.0049, 0.0049), method 10 (-0.0354, 0.0354)
PASS (28, 0, 0, 26) 95% method 8 (-0.0025, 0.0025), method 10 (-0.0352, 0.0352)
PASS (1,97,1,1) method 8 0.8737-0.9850 (method-10 lower not a golden, print slip)
PASS margin zero (54,0,0,0) and (0,30,0,0): phi 0
PASS negative phi (2,97,1,0) used as computed, methods agree
PASS T1 at 90%: method 10 0.203371-0.422641, phi 0.225374
PASS T1 at 90%: method 8 0.207473-0.419933
PASS n = 0: not estimable
PASS generated order rows: sha256 6411c6e3...ef80
PASS order file (CRLF, comment line) LF data rows match
PASS F vs O cells e,f,g,h = 25, 8, 3, 1 (n 37)
PASS F vs O estimate = 5/37
PASS F vs O method 10 and method 8 at 90% match the formula on the table
PASS F vs O O-b sensitivity (pair 1 out) = 25, 8, 2, 1
PASS F vs O G4 sensitivity (pair 38 O not complete) = 25, 8, 3, 2
PASS F vs O missing pairs 37, 38, 40
PASS pair 37: configuration (role_tool_turns 31)
PASS pair 38: cap stop inside the song (G4)
PASS pair 40: no folder, credit yield reason
PASS O vs O-min cells = 25, 7, 1, 3 (n 36)
PASS O vs O-min O-b sensitivity = 25, 7, 1, 2
PASS O vs O-min G4 sensitivity = 25, 7, 2, 3
PASS O vs O-min missing pairs 37-40
PASS pair 39 O-min: cap priority for O
PASS O pair 39 read from -a2; decoys never read
PASS booked not billed O = 0.5 (pair 39 attempt 1)
PASS O pair 1: transport failure after tokens
PASS O pair 3: rc file 4 overrides derived 0, not complete
PASS O pair 36: rc 0, committed, .mid not indexed -> not complete (O-d)
PASS F pair 10: rc derived
PASS F pairs 31, 32 (response.truncated) and 33-40 (provider.max_tokens): plan max-tokens stop
PASS F pairs 5, 6: plan refused
PASS F: 40 analysable, 28 complete, 2 refused, 10 stops
PASS O: 40 folders, 2 missing, 38 analysable, 1 operational, 33 complete, 1 transport
PASS O-min: 2 missing, 28 complete, 5 refused, 5 stops, tool calls max 0
PASS O repairs mean 10/38, max 2
PASS O repair reason codes = sent-for-repair codes
PASS O tool calls mean 740/38
PASS O loop_limit = 7 (pairs 5, 10, ..., 35)
PASS F plans >= 8192: 10; O: 5 (repaired 9000)
PASS F USD mean = (28 x 1.00 + 12 x 0.28) / 40
PASS O USD max 3.0, sum = 35 x 3.0 + 3 x 0.5
PASS O form: 33 measured, 29 all within
PASS O form parts 32/32/32/32/33
PASS F and O-min form: all within
PASS pop-1 9 sections within 8-9; chiptune-1 6 within 4+
PASS pair 4 length 100 s outside; pair 7 tempo; pair 9 key; pair 11 sections
PASS 3/4 metre read for folk-1 and waltz-1
PASS length measured 180 s at 74 BPM (lofi-1)
PASS O-T5: F failures completed by O = 5, 6, 31-35, 39
PASS O-T6: 2 metrics looked at, 25 pairs, medians +0.5 and -1.0
PASS O-T7 position: first [31, 38], second [30, 37]
PASS two runs byte-identical (markdown and JSON)
PASS markdown carries both labels
PASS empty roots: n 0, not estimable
71/71 checks passed
```

`python -I -B test_o_analysis.py --show` also prints the filled markdown (O-T1..O-T7) for the synthetic tree.
