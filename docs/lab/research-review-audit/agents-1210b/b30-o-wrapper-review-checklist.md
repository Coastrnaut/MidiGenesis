# b30: Review checklist for the protocol O wrapper, driver and order file

Written 2026-12-10, before engineering hands over the O wrapper, driver and order file. Outcome-blind: no O, O-min or
F outcome was read. Sources read: protocol O (`midi-frozen-vs-optimised-draft.md` §5 and O1-O6), rulings §30-§35 and
§39 (`rulings-2026-12-10.md`), the T2 models (`C:/GIT/MidiGenesis-tmp/mwt2.sh` 759b4d30, `t2run.sh`), the M3 driver
and wrapper (`mrun.sh`, `mw4.sh` a59a092d), `ks.sh`, `itemO-draft.md`, `midi-lane-studies-protocol.md` A3-A8, and
b4 and b12 in this folder.

How to use it. Each line is one check. "Read" means check it by reading the code. "Test" means demand a no-send
refusal test (rc 97, nothing run, refusal logged). A line marked **OPEN** needs a research ruling or amendment before
GO (see section 6). GO needs every line ticked and every OPEN item closed.

## 1. Wrapper checks (call it mwo.sh; usage `sh mwo.sh POSITION aisong <args>`)

### 1.1 Command and binary

- [ ] W1 Read + Test. Commands allowed: `aisong` only from the driver, and `spend-total` only when the wrapper itself
  reads the share (as in mwt2). Anything else exits 97.
- [ ] W2 Test. `fullsong` is refused in every form: as the command, after other words, with `--dry-run yes`, in any
  letter case the shell passes through. Its `--dry-run` is not honoured by the binary (mw4 comment), so no exception.
- [ ] W3 Read. One binary only, hard-coded:
  `C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release/mg_qt_tests.exe`. No binary argument, no
  `frozen|reserve` switch, no environment override.
- [ ] W4 Read + Test. sha256 checked before every run, dry runs included:
  `128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa`. A changed byte exits 97.
- [ ] W5 Read. If the base-build check (§39 condition) adds commits to a5e6992e2, both the path and the sha change,
  with a new identity report and copy-out. A new sha in the wrapper without a §39 re-check line is NO-GO.
- [ ] W6 Read. spend-total is read with this same v2 binary (lesson of §30: only the binary that keeps a share
  accounts it). The JSON is written to a fresh file (`rm -f` first) and parsed strictly; an unreadable value refuses.

### 1.2 Option form

- [ ] W7 Read + Test. Every option in `--opt value` form, once each. `--opt=value`, repeats, stray words and an
  option with no value are refused. A value starting with `--` is refused, except the text of `--brief`.
- [ ] W8 Read + Test. Allow-list, nothing else: `--provider --model --share --cap --effort --timeout --repo --seed
  --brief-id --brief --checkpoint --keep-copy --out --work --dry-run --duration`, plus the preset options of 1.4.
  Refused at least: `--max-calls`, `--preflight`, `--mock-record`, `--preset` (v2 presets carry role_tool_turns, §39),
  any option M3 did not pass and the preset does not name.
- [ ] W9 Read. Fixed values: `--provider claude`, `--model claude-opus-5-5`, `--effort high`, `--duration 180`,
  `--timeout 600`, `--repo C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769` (M3's command in mrun.sh/mw4).
- [ ] W10 Read. `--dry-run` only `yes` or `no`. A dry run sends nothing but is still logged with row, arm and W.

### 1.3 Row match (brief and seed per pair)

- [ ] W11 Read. Order file path and sha256 hard-coded and checked every run (section 3 gives the expected content).
- [ ] W12 Read. Brief file `C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt`, sha256
  `76e4d18c3718e9c89ccb1770d57863eee99ee2923746566af2a92dd8a1d86994`, checked every run. CR stripped as in mwt2.
- [ ] W13 Read + Test. POSITION must be 1..80, no leading zero. The row gives pair, brief id, seed and arm.
- [ ] W14 Read + Test. `--brief-id` equals the row's brief id; `--brief` equals that brief's text byte for byte;
  `--seed` equals the row's seed (4 or 5).
- [ ] W15 Read + Test. The arm is taken from the row, never from an argument. The arm decides the preset (1.4).

### 1.4 Preset per arm

- [ ] W16 Read + Test. **O rows:** `--role-tool-turns 32`; the repairs option at 5; `--role-max-tokens` and
  `--session-output-tokens` at the exact numbers written in the pinning amendment (**OPEN-1**). All four required.
  `--role-tools` absent (absent means on; one form only, so `--role-tools on` is refused too).
- [ ] W17 Read + Test. **O-min rows (T0, §39):** `--role-tools off`; `--role-tool-turns` absent (refused if present,
  any value); every other preset option identical to the O row of the same pair (repairs, role max tokens, session
  output tokens, and plan or max tokens if OPEN-2 adds them).
- [ ] W18 Read. The preset values sit in one place in the wrapper (or one pinned preset file with its sha), used for
  both arms, so O and O-min cannot drift apart.
- [ ] W19 Read. Any option outside protocol O's list is refused. If OPEN-2 rules that `--plan-max-tokens` or
  `--max-tokens` is part of the preset, it is required at its pinned value on both arms; otherwise it is refused.

### 1.5 Order and state

- [ ] W20 Read + Test. One stream through a state file (as mwt2's t2-state.txt). A send must be the last started
  position again (a resume) or the next one. Skipping, going back and starting at 2 are refused.
- [ ] W21 Read. The state is written only after every check passes, right before `exec`. Report if a failed exec can
  leave the state advanced (mwt2 has the same order; acceptable if the driver logs it).
- [ ] W22 Read. A resume of the current position must reuse that row's `--out` and `--checkpoint` (resume only of the
  current song, §5 Order). An attempt 2 after a 0-token spend refusal follows the driver rule in D12.

### 1.6 Keys (§33)

- [ ] W23 Read + Test. A send is allowed only when the active key read from spend-total is key-5 (exact label as the
  key ring stores it). Any other active key refuses, unless W24's marker is present.
- [ ] W24 Read + Test. Keys 3-4 are allowed only when the marker file (name pinned in the wrapper, written by the lead
  and named in a research ruling) states that the frozen lines have ended. Without the marker, a key-3 or key-4 send
  is refused.
- [ ] W25 Read. How key-5 is selected for the v2 process while the frozen lines use key-3 or key-4 must be shown in
  code (an option, a separate ring, or caps). **OPEN-3** if the ring has one active key for both builds.
- [ ] W26 Read. The wrapper never calls ks.sh `keyswitch` and never caps a key.

### 1.7 Money

- [ ] W27 Read. Share: one named share used only by lane O (§4: own spend file and share). **OPEN-4**: which share.
- [ ] W28 Read. S0 (the share's spent at O's first send, O2) is read once and stored in a file whose value and time are
  logged; the wrapper reads it, never recomputes it.
- [ ] W29 Read + Test. Per send: `--cap` <= min(S + W, S0 + 300.00) + 1e-6, with S the share's spent at launch and W
  this line's own dry-run worst case (dry run made by the wrapper with the same preset, as mwt2 does).
- [ ] W30 Read. The 300.00 bound covers O and O-min together (O5 item 4). There is no second cap for O-min.
- [ ] W31 Read. If the share is not O's alone, S - S0 overstates O's spend; that is conservative but must be stated.
  If S0 + 300 would exceed the share's own limit in the binary, the binary limit is the hard stop.

### 1.8 Outputs and labels

- [ ] W32 Read + Test. `--out` must be `C:/GIT/MidiGenesis-out/midi/O/p<NN>_<brief>_s<seed>_<arm>` plus an optional
  `-a<k>` attempt suffix, matching the row. `--checkpoint` is `<out>/checkpoint.jsonl`, `--work` is `<out>-work`.
- [ ] W33 Read + Test. A send to an `--out` that exists is refused, unless it is the current position's resume (its
  checkpoint exists and the state names this position). Nothing is overwritten (O3).
- [ ] W34 Read. `--keep-copy` is `C:/GIT/MidiGenesis-out/midi/O/songs` (or one folder per arm). Show that two arms of
  one pair cannot write the same file name; if names are not unique per run, require one folder per arm.
- [ ] W35 Read. Every log line carries the label: "optimised build v2 65bcd68d7, MIDI lane exploratory comparison O;
  not RC1, not evidence of record". O-min lines add the pilot label (**OPEN-5**: which wording).
- [ ] W36 Read. The log is fixed (not redirectable), appended, and records binary sha, wrapper sha, position, pair,
  arm, brief, seed, key, S, S0, W, cap and the full args.

### 1.9 Time

- [ ] W37 Read + Test. No send starts at or after Sat 2026-12-12 22:30 EST. Check the clock is EST, not UTC.

## 2. Driver checks (call it orun.sh)

- [ ] D1 Read. At start it checks the wrapper's sha256 and the order file's sha256, and logs both with the binary sha.
- [ ] D2 Read. It walks the order file rows in file order, one song at a time: pairs 1-40 in brief order, seed 4
  before seed 5, O first on odd pairs and O-min first on even pairs (§34 O-f). It never builds its own order.
- [ ] D3 Read. Both arms of a pair run back to back with no other O song between them (O5 item 2).
- [ ] D4 Read. Per song: read S, take W by dry run through the wrapper, apply the credit gate, compute
  C = min(S + W, S0 + 300.00), send through the wrapper, read S again.
- [ ] D5 Read. Credit gate as §4: 800 - ring-gap - ring spent since 22:45 (RING0 135.753128), summed over both rings
  if v2 keeps its own, minus W, against the reserve term in use. The formula, ring-gap.txt path and RING0 are logged
  per song. A fail stops the driver with "credit gate" as the missing reason; it does not skip rows.
- [ ] D6 Read. Per-song start and end log lines: time, position, pair, arm, brief, seed, key, S before and after, W,
  C, rc, minutes, charged, calls, failed calls, tool calls, committed, plan status, uncertain-not-resent,
  dispatched-without-result (the t2run INFO line, plus `role_tools` and repairs used).
- [ ] D7 Read. Each start and end line names the frozen lane's line running at that moment (§4).
- [ ] D8 Read. Process check uses the driver's own PIDs only. t2run's `laneproc` matches any `reserve-build` or
  `r6-evidence` process, so it would stop O whenever a frozen line runs beside it. That pattern is NO-GO here.
- [ ] D9 Read. Tail alarm: a song charged over 6.00 USD (S after - S before, or the wire charge if S is shared)
  pauses after that song (exit 6) until research writes the GO file (**OPEN-6**: name with the arm).
- [ ] D10 Read. rc 0: next row. rc 3 (plan refused, provider max-tokens, cap stop after tokens): logged as an outcome,
  not resent, next row. Any other rc: stop, no resend. An uncertain or no-resend state: stop.
- [ ] D11 Read. Spend refusal ("reached your specified API usage limits", "credit balance is too low" or another
  billing refusal) on key-5: the driver stops at once, starts no later row, logs the cell with "key-5 dry", and does
  not call ks.sh keyswitch.
- [ ] D12 Read. Rerun of a refused cell (§32 update 2, §33): only after W24's marker exists; the same position, brief,
  seed, arm and preset; attempt 2; attempt 1's folder and log kept untouched. State which form is used: resume on the
  same checkpoint and `--out` (mrun7 pattern, §32 update 3) or a fresh `-a2` folder (t2run pattern). A refusal after
  answered calls must use the checkpoint resume, so no answered call is sent twice. **OPEN-7** if not stated.
- [ ] D13 Read. A cell that failed after tokens were produced is never resent.
- [ ] D14 Read. Yield (§33): before each song, if keys 3 and 4 have both had their refusal (keys-switched.txt holds both)
  and the frozen lines now draw on key-5, O stops at that song boundary. The remaining cells get the missing reason
  "credit: yielded to registered lines".
- [ ] D15 Read. Cap stop: when S0 + 300.00 - S is below the next row's W, O stops. O pairs take priority over O-min
  pairs (O5 item 4): the driver must state the rule (**OPEN-8**). Every intended cell not run is logged with its reason
  (cap, yield, key-5 dry, time stop, credit gate, all keys refused).
- [ ] D16 Read. Time stop at Sat 22:30 EST: no row starts after it; the cut is logged with the pair count.
- [ ] D17 Read. Resume arguments (first position, attempt suffix) as in t2run 611ed183: rows before the first position
  are logged as skipped, with no dry run and no send. The wrapper's order check still applies.
- [ ] D18 Read. Production does not start from this driver. Production batches need their own pinned preset file per
  batch and a dated research note (O3 item 4, itemO), after the 80 comparison cells.

## 3. Expected order file

Derived from §5 Order, O5 item 2 and §34 O-f. Brief order is the file order of m-batch-briefs-v1.txt (76e4d18c…, as
listed in b12). Columns `position|pair|brief_id|seed|arm`. Arm tokens here are `O` and `Omin`; if engineering uses
other tokens or columns, map them first, then diff.

Data rows only (no comment lines), LF line ends, trailing LF: sha256
`6411c6e30ae2a589acdca21ddb7609fff3afe7d20145829d157364fcb1e7ef80`. Check with `grep -v '^#' <file> | sha256sum`.

```
1|1|lofi-1|4|O
2|1|lofi-1|4|Omin
3|2|lofi-1|5|Omin
4|2|lofi-1|5|O
5|3|pop-1|4|O
6|3|pop-1|4|Omin
7|4|pop-1|5|Omin
8|4|pop-1|5|O
9|5|house-1|4|O
10|5|house-1|4|Omin
11|6|house-1|5|Omin
12|6|house-1|5|O
13|7|ambient-1|4|O
14|7|ambient-1|4|Omin
15|8|ambient-1|5|Omin
16|8|ambient-1|5|O
17|9|funk-1|4|O
18|9|funk-1|4|Omin
19|10|funk-1|5|Omin
20|10|funk-1|5|O
21|11|jazz-1|4|O
22|11|jazz-1|4|Omin
23|12|jazz-1|5|Omin
24|12|jazz-1|5|O
25|13|cinematic-1|4|O
26|13|cinematic-1|4|Omin
27|14|cinematic-1|5|Omin
28|14|cinematic-1|5|O
29|15|synthwave-1|4|O
30|15|synthwave-1|4|Omin
31|16|synthwave-1|5|Omin
32|16|synthwave-1|5|O
33|17|rock-1|4|O
34|17|rock-1|4|Omin
35|18|rock-1|5|Omin
36|18|rock-1|5|O
37|19|dnb-1|4|O
38|19|dnb-1|4|Omin
39|20|dnb-1|5|Omin
40|20|dnb-1|5|O
41|21|reggae-1|4|O
42|21|reggae-1|4|Omin
43|22|reggae-1|5|Omin
44|22|reggae-1|5|O
45|23|folk-1|4|O
46|23|folk-1|4|Omin
47|24|folk-1|5|Omin
48|24|folk-1|5|O
49|25|techno-1|4|O
50|25|techno-1|4|Omin
51|26|techno-1|5|Omin
52|26|techno-1|5|O
53|27|rnb-1|4|O
54|27|rnb-1|4|Omin
55|28|rnb-1|5|Omin
56|28|rnb-1|5|O
57|29|latin-1|4|O
58|29|latin-1|4|Omin
59|30|latin-1|5|Omin
60|30|latin-1|5|O
61|31|trap-1|4|O
62|31|trap-1|4|Omin
63|32|trap-1|5|Omin
64|32|trap-1|5|O
65|33|waltz-1|4|O
66|33|waltz-1|4|Omin
67|34|waltz-1|5|Omin
68|34|waltz-1|5|O
69|35|chiptune-1|4|O
70|35|chiptune-1|4|Omin
71|36|chiptune-1|5|Omin
72|36|chiptune-1|5|O
73|37|gospel-1|4|O
74|37|gospel-1|4|Omin
75|38|gospel-1|5|Omin
76|38|gospel-1|5|O
77|39|idm-1|4|O
78|39|idm-1|4|Omin
79|40|idm-1|5|Omin
80|40|idm-1|5|O
```

Quick checks: 80 rows; 40 `O` and 40 `Omin`; each pair has one of each; odd pairs start with `O`. Consequence worth
knowing: every brief has seed 4 with O first and seed 5 with O-min first, so position is balanced within each brief.

The header comment should name the brief file and its sha256, the rule (§34 O-f) and the column list. No shuffle and no
random seed are involved.

## 4. No-send refusal tests to demand (all rc 97, nothing run, refusal in the log)

Run on the pinned wrapper with a fake spend-total where needed (mw2-fake-st.json pattern). Name the test file and its
sha256 in the pinning amendment.

1. `fullsong` as the command.
2. `fullsong ... --dry-run yes`.
3. Command `bench` (or any other).
4. Binary with one byte changed (or a copied binary at another path).
5. Order file with one byte changed.
6. Brief file with one byte changed.
7. Position 0, 81, `01`, `x`.
8. Row 1 with seed 5.
9. Row 1 with brief id `pop-1`.
10. Row 1 with the brief text changed by one character.
11. O row with `--role-tool-turns 31` and with it absent.
12. O row with the repairs option at 4 and absent.
13. O row with `--role-max-tokens` or `--session-output-tokens` one below the pinned value, and absent.
14. O row with `--role-tools off`; O row with `--role-tools on`.
15. O-min row (row 2) without `--role-tools off`.
16. O-min row with `--role-tools off --role-tool-turns 2`.
17. O-min row with `--role-tools off --role-tool-turns 32`.
18. O-min row with a different repairs or token value from the O row.
19. `--role-tools none` (unknown value).
20. `--preset <any file>`; `--mock-record x`; `--max-calls 32`; `--preflight yes`.
21. `--effort medium`; `--duration 240`; `--timeout 900`; another `--repo`; another `--model`.
22. Wrong `--share` (each other share).
23. `--seed=4` form; `--seed` repeated; stray word.
24. First send at position 2; state 4 then send 6; state 4 then send 3.
25. Send with `--cap` one cent above min(S + W, S0 + 300.00), with a fake S near S0 + 300.
26. Send with no `--cap` or no `--checkpoint`.
27. Send with active key key-3 and no frozen-ended marker; same with key-4.
28. Send to an `--out` that exists, not the current position.
29. `--out` not matching the row (wrong arm or pair in the name).
30. Send with the clock after Sat 2026-12-12 22:30 EST (fake time hook, or read only if no hook exists).

Positive controls (must pass, dry run only, nothing sent): row 1 dry run on O; row 2 dry run on O-min; both log W.
W for the O-min row should be well below O's (§39: P002 16.23 off vs 46.70 on).

Driver tests by reading or mock (no send): wrapper sha mismatch stops; 6.00 alarm path exits 6; key-5 refusal stops
with no keyswitch call; the yield check fires on a keys-switched.txt holding key-3 and key-4; a rc 3 continues; rc 4
stops; FROW/SUF skip logs and sends nothing.

## 5. Points itemO must state (the deviation entry)

itemO-draft.md is stale in several places. The entry on main must state:

1. Owner words, verbatim with times: PM 09:46 (four answers), ~09:50 "$300 (Recommended)", 10:01 "Keep all; window
   stops it (Recommended)", 11:04 "Fold into O, ~$30-100 (Recommended)", 11:08 "Tools off if ready, else 2"; lead
   session 11:07 "as recommended" (key split); and the owner's spend words given in the lead session.
2. Protocol O's sha256 after the pinning amendment (not ef0f687f…, which predates O6 and the pins).
3. Build: chore/reserve-role-tools-off 65bcd68d7 on a5e6992e2; binary path and sha256 128b46a9…1dfa; identity
   reports (63/63, a5e6992e2 vs 65bcd68d7, and the v2-vs-frozen defaults record of GO condition 1); test logs.
4. The preset as numbers, not words: role tool turns 32, repairs 5 (option name), role max tokens, session output
   tokens, and plan or max tokens if OPEN-2 adds them.
5. O-min = T0, `--role-tools off`, no `--role-tool-turns`, never switched (§39); its label.
6. Baseline F: M3 as recorded (3190b5597, mw4 a59a092d), with O1's correction (2 plan refused, 9 provider max-tokens,
   29 rc 0) and §34 O-c (no F cell is operational missingness).
7. Order file path and sha256; wrapper, driver and test-file paths and sha256s.
8. Keys: O on key-5 only; frozen lines on key-3 then key-4; key-5 dry stops O, which resumes on keys 3-4 only after
   the frozen lines end, rerunning the same cell; O yields at a song boundary if the frozen lines take key-5. This
   replaces itemO-draft's "keys 4-5 ... frozen lane on keys 2-3, ks.sh limited to 2-3".
9. Share named for O, S0 and its read time; the cap: C <= min(S + W, S0 + 300.00); O-min inside the 300.00; O pairs
   before O-min pairs at the cap; production cut first and only after the 80 cells.
10. 6.00 USD tail alarm and the GO file name; credit gate formula; no start after Sat 22:30 EST; nothing in Sunday's
    quiet window.
11. rc rules: rc 3 outcome, continue; other rc stop; a 0-token spend refusal is rerun as the same cell (attempt 2,
    attempt 1 kept); a failure after tokens is never resent.
12. Missing reasons reported, not failures: cap, yield, key-5 dry, time stop, credit gate.
13. Outputs: folder naming, keep-copy, the sha256 index, nothing overwritten.
14. Labels: "not RC1, not evidence of record"; the O-min pilot label; production labelled production, no comparison.
15. Primary F vs O (paired completion, Newcombe method 10 with the continuity-corrected phi, §36); O vs O-min a separate
    exploratory contrast; no pooling; O4 listening unchanged (F vs O only); O5 item 5 independence of the 400 USD study.
16. Parallel running: the cross-process ledger test name and result (GO condition 2), and that each log names the
    other lane's line.

## 6. Protocol ambiguities found (rule before GO)

- **OPEN-1 Preset numbers.** §5 says "the documented model maximum v2 accepts" for `--role-max-tokens` and
  `--session-output-tokens`. No number is written. The pinning amendment must write them. Note: with both at their
  maximum, one long role answer can use most of the session total, which brings back the session-starvation co-factor
  of T2's A4. Report `budget.tokens` refusals and reduced caps per arm.
- **OPEN-2 Plan tokens.** §5 says "No other option changes", so `--plan-max-tokens` stays at M3's default (8192, the
  limit behind 9 of F's 11 rc 3 stops, O1). itemO-draft lists "plan max tokens <v> ... at the documented model
  maximum", and O3 item 3 measures plan length "against the old 8192 limit". These conflict. Rule which holds.
- **OPEN-2b Repairs option.** §2 says repairs "if the v2 build adds them"; §5 fixes "aisong repairs 5". §39 reviews only
  `--role-tools`. Confirm 65bcd68d7 (or its base) has a repairs option and its name; if not, amend the preset before GO.
- **OPEN-3 Key selection.** The key ring shows one `key_ring.active` (ks.sh). How O is held to key-5 while the frozen
  lines use key-3 or key-4 at the same time is not stated. Also the frozen ks.sh would move 3 -> 4 -> 5 by itself;
  that is the §33 yield case, and the O driver must detect it.
- **OPEN-4 Share.** §5 says "Engineering MIDI share (or the share the owner's spend words name)"; §4 asks for O's own
  share; itemO-draft leaves `<share>`. M3 ran on the engineering share, which other lanes still use. If O shares it,
  S - S0 is not O's spend. Name the share.
- **OPEN-5 O-min label.** O6 item 4 says T0 is "exploratory tools-off pilot on development briefs"; §39's caveat says
  "labelled 'exploratory tool-turn pilot' as in O5". Pick one.
- **OPEN-6 GO file name.** §5's `O-GO-<brief>-s<seed>` does not name the arm, and each pair has two songs. Suggest
  `O-GO-p<NN>-<brief>-s<seed>-<arm>`.
- **OPEN-7 Rerun form.** §32 allows both a checkpoint resume and a fresh `-a2` folder. For O, a refusal after answered
  calls should resume on the checkpoint. State the rule.
- **OPEN-8 Cap priority.** O5 item 4 puts O pairs before O-min pairs at the cap, but the order interleaves them. The
  driver needs a rule, for example: at a pair's start, if room < W(O) + W(O-min), run only O cells from then on in
  the fixed order and log each skipped O-min cell "cap: O prioritised". Rule it before GO.
- **Also note.** O2 and §2 speak of "40 O songs"; with O5 the comparison is 80 cells. The S0 + 300 cap is unchanged.
  The frozen RING0 and ring-gap rule assume one ring; if v2 keeps its own ring, the gate must sum both (§4).
