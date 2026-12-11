# MIDI-lane exploratory studies T1 and T2: frozen protocol (2026-12-09, about 23:30 EST)

Status: exploratory, MIDI lane, **not evidence**. Never pooled with RC1 or the paper's evidence. Frozen at the commit
that adds this file; its sha256 is sent to the PM before any T1 or T2 send. A change before the first send is an
appended, dated amendment; after the first send nothing in sections 1-4 changes, and any departure is disclosed.

Owner decisions, verbatim:
- Research session, 23:09 EST 2026-12-09: "can wwe add automatic key switching that doesnt interrupt runs as a new
  feature to the backlog, yes i approve the two studies, we can do them both, execute about half the midids on the
  frozen build and half on the new optmized build fi thats possible".
- PM session, 23:09 EST: "Both T1 and T2 (Recommended)", on the designs in midi-tooluse-synthesis.md (0bbc15a6f).

Background and rationale: midi-tooluse-synthesis.md, midi-tooluse-evidence.md, midi-tooluse-traces.md,
midi-tooluse-literature.md. Listening claims are left to the owner's own blind A/B; research makes none.

## 1. Common rules (both studies)

- Every paid line goes through the lead's MIDI-lane wrapper at a research-approved sha256, under the per-song or
  per-line credit gate, the 6.00 USD per-song tail alarm (T2) or 1.00 USD per-cell tail alarm (T1), the standing
  automatic key-switching rule (rc1-supplement-block-checks.md, 8e6d52316) and the interleave with the R-blocks.
- Time stops: no new T1 line after Sat 2026-12-12 22:00 EST; no new T2 song after 22:30 EST.
- Briefs and prompts: never holdout.json or anything sealed. T1 uses the tuning set P001-P030 only. T2 uses MIDI-lane
  briefs only (not the tuning set).
- Every output carries its build sha, wrapper sha, share and the label "MIDI lane exploratory, not evidence".
- Analysis runs only after the study's last line ends (no interim look). Provider-refused requests are operational
  missingness, not outcomes. Results are reported with n, cost, every failure and every exclusion.

## 2. T1: bench tool budget on the frozen binary

- **Binary.** Frozen 3190b5597 (mg_qt_tests.exe sha256 379ee276…eb741), re-hash 46/46 before the line.
- **Share.** engineering. Label: "MIDI lane exploratory study T1, engineering share; not evidence".
- **Line (one bench line, 120 cells).** `bench --provider claude --model claude-opus-5-5 --share engineering --cap C
  --timeout 600 --repo W --effort medium --arms claude-direct-mgl,claude-tools --prompts 30 --seeds 2,3 --repairs 1
  --tool-iterations 6 --a4 no --checkpoint <fresh> --keep-copy <T1>/songs --out <T1>`, with C = S + the line's
  `--dry-run yes` worst case (logged). `--tool-iterations` applies to the claude-tools arm only. Cell order is the
  binary's own.
- **Unit and pairing.** A pair is (prompt, seed) with both arms present: up to 60 pairs.
- **Primary outcome.** Accepted cell (the bench's own acceptance field) per arm. Estimand: paired difference in
  acceptance, tools minus direct, over complete pairs; 90% two-sided interval by the paired Newcombe hybrid score
  method (Newcombe 1998, method 10).
- **Secondary.** loop_limit cells in the tools arm; provider calls and repair turns per cell; USD per accepted cell per
  arm (total charged USD of the arm / its accepted cells); offline diagnostics of the kept plans as guards only.
- **Decision rules.**
  - (a) Limit no longer binding: at most 3 of the tools arm's cells end in `tool.loop_limit` (scaled to 5% of the
    tools cells run if fewer than 60 run).
  - (b) Not worse: point estimate >= 0 and the 90% lower bound > -0.10.
  - (c) Cost: tools USD per accepted cell <= 2 x direct USD per accepted cell.
  - All three hold: "the validator tool loop pays at limit 6 on this task". (a) fails: "limit 6 still binding".
    (a) holds and (b) or (c) fails: "no benefit per USD shown at limit 6".
- **Exclusions.** Pairs with a provider-refused cell are excluded from the primary analysis and listed; sensitivity
  analysis counts the refused cell as not accepted.
- **Stops.** Any rc other than 0, apart from a pre-ruled key-switch cause, stops the line; nothing is resent. A resume
  on the same checkpoint follows the standing key rule. If the line is cut, complete pairs are analysed and the cut is
  reported.
- **Kept MIDI.** Compiled plan-only songs under <T1>/songs with index.csv and sha256; recompiled offline at 0 USD if
  needed. They count toward the frozen-build half of the MIDI lane.

## 3. T2: role answer length and turns on the optimised reserve build

- **Binary.** The optimised reserve build (new sha256, recorded here by amendment before the first send) with
  reserve-only `--role-max-tokens` (default 400) and `--role-tool-turns` (default 4, range 2..8). Before the first
  send research checks the build's test record that both defaults are byte-identical to the current reserve build.
  Label: "unfrozen build <sha>, MIDI lane exploratory study T2; not evidence". The lead appends the deviation entry
  with the owner's words before the first send.
- **Share.** reserve (100 USD cap, enforced by the binary).
- **Cells.** 2 x 2: role tokens {400, 1500} x role turns {4, 8}.
- **Briefs and seeds.** The first 12 MIDI-lane briefs, by id, from the lead's M-batch brief list, recorded with the
  list's sha256 by amendment before the first send; seeds 1 and 2. Blocks: 12 x 2 = 24; songs: 96.
- **Line per song.** `aisong --provider claude --model claude-opus-5-5 --share reserve --cap C --effort high
  --duration 180 --timeout 600 --repo W --seed s --brief-id <id> --brief "<text>" --role-max-tokens t
  --role-tool-turns k --checkpoint <fresh> --keep-copy <T2>/songs --out <T2>/<id>_s<s>_t<t>_k<k> --work <fresh>`,
  other options at their defaults, C = S + that configuration's dry-run worst case.
- **Order.** Brief-major in list order, then seed 1 before seed 2; inside each block the 4 cells in a random order
  drawn before the first send with Python `random.Random(20261209)` shuffling the 4 cells per block in turn, written
  to an order file whose sha256 is recorded by amendment. One song at a time.
- **Primary outcome.** Role-loop failure rate per song = role loops ending in `response.tool_input`,
  `response.truncated` or `tool.loop_limit`, divided by role loops in that song (from the run's own records).
- **Estimands.** Over complete blocks: tokens effect = mean over blocks of [mean(f(400,4), f(400,8)) -
  mean(f(1500,4), f(1500,8))]; turns effect on loop_limit hits per song = mean over blocks of [mean(h(.,4)) -
  mean(h(.,8))]; turns effect on approved proposals per song likewise (8 minus 4). 90% percentile bootstrap intervals
  over blocks (10,000 resamples, seed 20261209).
- **Decision rules.**
  - Tokens positive: the mean failure rate at 1500 (over both turn settings) <= 0.30, the tokens effect's 90% lower
    bound > 0, completed songs at 1500 >= completed songs at 400 minus 1 per 24, and mean USD per song at 1500
    <= 2 x at 400.
  - Turns positive: both turns intervals exclude 0 in the favourable direction (fewer loop_limit hits and more approved
    proposals at 8).
- **Secondary.** Approved proposals per song, song completion, plan validity, offline diagnostics as guards, USD and
  wall time per song.
- **Exclusions and stops.** Only complete 4-cell blocks enter the paired analysis; incomplete blocks are listed. A song
  stopped by the cap, a key refusal or the reserve's 100 USD limit is logged, not rerun. The reserve cap ends the
  study; the cut is reported with the number of complete blocks.
- **Listening.** Optional, owner only: blind pairs (400, 4) vs (1500, k*) on the same brief and seed, where k* is 8 if
  turns are positive and 4 otherwise; randomised order; the answer key is kept outside the listening folder.

## 4. The rest of the optimised-build half

- The owner asked for about half the MIDI songs on each build, if possible. After T2's last song, the other
  optimised-build songs use role tokens 1500 and role turns k* (4 until T2 is analysed). Frozen-build and
  optimised-build batches alternate by brief over the same briefs and seeds where possible, so a time stop leaves the
  halves balanced.
- If the optimised build is not GO by Thursday 2026-12-10 20:00 EST, every MIDI song stays on the frozen build and the
  split is reported as not possible; T2 is then not run.
- Comparisons between the two halves are descriptive only (different builds, different settings); no claim is made.

## 5. Amendments (recorded before any T1 or T2 send)

**A1 (2026-12-10, research): definition of "accepted" in T1, a clarification before the first send.**
Section 2 defines the primary outcome as "the bench's own acceptance field". The bench cell record has two fields that could be read that way (src/evolution/comparative_benchmark.cpp at 3190b5597):
- `status`, which is "ok" only when the MGL compiler accepted a plan (set at :310 in `finishCell`, which the real arm reaches at :596);
- an integer `accepted`, which counts the refinement stage's accepted proposals (:136, :831). It is not plan acceptance, and with `--a4 no` it does not measure the plan at all.

**A1 fixes the reading:**
- **Accepted cell:** `status == "ok"`.
- **Repair turns:** the `repairs` field.
- **loop_limit:** the `error` code of a tools-arm cell.
- The `accepted` integer is not used.

Nothing else changes: arms, cells, order, estimand, interval, decision rules and stops stay as frozen. This amendment is made before any T1 send, so the analysis stays pre-specified.

**A2 (2026-12-10, research, before any T1 send): T1 runs as two seed halves.**

- **Why.** The full line's dry-run worst case is W = 405.225980 USD: claude-tools at (1 + 1 repair) × 6 iterations × 8192 tokens. That exceeds the engineering share cap, so the binary refused it (S 1.416072 + W > 400.00). Nothing was sent; the expected actual cost is still about 30-40 USD.
- **The change.** The frozen line runs as two lines that differ only in `--seeds`:
  - first `--seeds 2`, then `--seeds 3`;
  - every other flag is unchanged: arms `claude-direct-mgl,claude-tools`, `--prompts 30`, `--repairs 1`, `--tool-iterations 6`, `--a4 no`, `--effort medium`.
- **Bound and gate per half:**
  - each half has its own dry-run W (about 203) and its own cap of min(S + W, share cap), with S re-read before each half;
  - each half passes the per-line credit gate on its own W.
- **Why the analysis is unaffected.** A pair is (prompt, seed), and both arms of a pair are in the same half. So pairing, the estimand, the interval method and the decision rules are as frozen.
- **If only the seed-2 half completes** (time stop or credit): the analysis uses its complete pairs, and the report says so.
  - Rule (a) keeps its rate: at most 1 loop_limit cell out of 30 tools cells (3 out of 60 scaled; 1.5 rounded down).
  - Rules (b) and (c) apply unchanged.
- **Not chosen:**
  - (a) the research share: it is held for the evidence lane until the sentinel and for MIDI leftover after;
  - (c) fewer tool iterations: that changes the question the study asks;
  - (d) waiting: the room only shrinks.

**A3 (2026-12-10, research, before any T2 send): T2 briefs and order recorded.**

- **Briefs.** The lead's M-batch list is `midi/briefs/m-batch-briefs-v1.txt` in MidiGenesis-out c40b9a6, 20 original briefs, sha256 76e4d18c3718e9c89ccb1770d57863eee99ee2923746566af2a92dd8a1d86994.
  - Its first 12 lines are byte-identical to `midi/briefs/t2-briefs-12.txt` (sha256 ac89bd404e830e014d9e8d339d0849ea5bc759946cede63f79865125f34c1466): lofi-1, pop-1, house-1, ambient-1, funk-1, jazz-1, cinematic-1, synthwave-1, rock-1, dnb-1, reggae-1, folk-1.
  - Research read the 12 brief texts. They are genre, key, tempo, instrumentation and form descriptions, with no artist or song names.
- **Order.** `docs/lab/research-review-audit/t2-order.txt` at research/paper 9a1b3a0d5, committed LF bytes sha256 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7.
  - 96 rows (position, block, brief, seed, role tokens, role turns).
  - Brief-major in list order, seed 1 then seed 2; the 4 cells per block shuffled in turn by Python 3.12.10 `random.Random(20261209)`.
- **Still to record before the first T2 send:**
  - the optimised build's sha256, with its test record showing both defaults byte-identical;
  - the lead's deviation entry.

**A4 (2026-12-10, research, before any T2 send): the session output-token total, the build and the failure definition.**

- **Build.** chore/reserve-share-midi 854a9d5ec (base 102204dcb); binaries in MidiGenesis-out `reserve-build/854a9d5ec/release`, 35 files, manifest sha256 86189d24…505f5f; mg_qt_tests.exe sha256 8c846ad338bef9502859687187f3ccd2056cf7e3396b7a2803d76a287809dc23; label "unfrozen build 854a9d5ec, MIDI lane".
  - **Defaults:** the lead reports that the default flags are byte-identical to explicit 400/4 (request hashes and final score hash, core and Qt).
  - **Before the first send,** the test logs are copied into the out repo and their path and sha256 are added here.
  - **Unchanged:** the lead composer's 1024 and the critic's 800. The melody hooks request stays at 600 unless the role cap exceeds 600; at 1500 it follows the role cap. This applies equally to both 1500 cells and is reported.
- **The co-factor.** Every aisong session has a fixed output-token total of 8192 (`outputTokensPerSession`). At 1500 it can run out after about 5 long answers. Later roles then get a smaller cap, are truncated, or are refused unsent (`budget.tokens`). Left as it is, the 1500 cells would partly measure session starvation. Worse, the frozen primary outcome would not count those refusals.
- **Failure definition (applies in every case below).** A role loop also counts as failed when its request is refused unsent for `budget.tokens`, or when its granted output cap is below the cell's role cap because the session total ran low. `budget.tokens` refusals and reduced caps are logged per song and reported per cell.
- **A4-b (if the owner approves the build change):** `--session-output-tokens`, default 8192, byte-identical when absent.
  - All four cells run with the same session total of **32768**, so the only factors are role cap and turns.
  - Check: at 32768, `budget.tokens` refusals and reduced caps should be 0 in the 400 cells. If any appear in any cell, the report states their count per cell.
  - The 400 cells then differ from the product default only in the session total; the report says so.
  - The new build's sha256 and its byte-identical-defaults record replace the build line above before the first send.
- **A4-a (if the owner does not approve the build change):** run the build as it is, with the session total 8192 in all cells.
  - Under the widened failure definition, the 1500 cells answer a narrower question: "longer role answers within the product's current session budget".
  - The report names the session total as a co-factor and gives `budget.tokens` refusals and reduced caps per cell.
  - The decision rules stay as frozen.
- **Not chosen:** (c), lowering 1500 to 800. That changes the question, and 800 is still about 2x the cap that cut 70 of 491 role tool calls mid-write.
- **Wrapper.** The T2 wrapper accepts only `--role-max-tokens` 400 or 1500 and `--role-tool-turns` 4 or 8 on the reserve pair, plus `--session-output-tokens` exactly 32768 under A4-b. Every song must match its t2-order.txt row.

**A5 (2026-12-10, research, before any T2 send): the owner's choice of A4-b and the two-stream layout.**

- **Owner's words** (relayed verbatim by the PM, PM session, Thu Dec 10 ~08:20 EST): "Add the setting (Recommended)" for the T2 session budget, and "Two at once (Recommended)" for the MIDI lane. A4-b applies; A4-a lapses.
- **Session total per cell.** One value for all four cells: `--session-output-tokens 32768`. The 400 cells do not keep 8192.
  - A total that differs between cells would put the session total back into the contrast, which A4 exists to remove.
  - The (400, 4) cell is therefore the study baseline, not the product default. The product-default behaviour is the frozen build's songs. Those songs are referenced descriptively only and never enter a T2 estimand.
- **Two streams.** T2 may run as two streams, A and B. The unit of assignment is the 4-cell block, never a row.
  - Block b (1..24) has brief index i = ceil(b/2) and seed s. It goes to stream A when i + s is even and to stream B otherwise. Each stream then has 12 blocks, every brief once, and 6 blocks of each seed.
  - Each stream runs its blocks in t2-order.txt order. Inside each block it runs the four rows in file order, one song at a time. All four songs of a block run on the same stream with no other T2 song between them on that stream.
  - A parity split by row was rejected: it leaves the cells unbalanced across streams (400/8: 19 vs 5). It would also put one block's songs on two streams at different times.
  - The stream id and the start and end times are logged per song. A stream may not start a block until its previous block has ended.
- **Shared limits.** Both streams draw on the one reserve share.
  - Each song's C is computed at its launch from the share's ledger, including the other stream's pending worst case: S = spent + pending, plus W.
  - The binary's 100 USD reserve limit stays the hard stop.
  - A key refusal in either stream switches the key under the owner's automatic key-switch rule. The song in flight is logged and not rerun, and both streams resume at their next song boundary.
- **Stops and incomplete blocks.** When the reserve cap ends the study, each stream may leave one incomplete block (at most 2 in all). They are listed and excluded from the paired analysis, as before.
- **Wrapper v6.** It enforces the block-to-stream rule above, the row order within each stream, `--session-output-tokens 32768` on every T2 song, and the A4 value set. It refuses any line that does not match its t2-order.txt row and stream.
- **Still before the first send:**
  - the new build's sha256 and its byte-identical record for an absent flag against explicit 8192, replacing A4's build line;
  - the test-log path and sha256 in the out repo;
  - the lead's deviation entry with the owner's words.

**A6 (2026-12-10, research, before any T2 send): one stream; A5's two-stream part lapses.**

- **Why.** Every real_validation key-ring run takes the machine-wide lock `Local\MidiGenesisRealKeyRingRun` without waiting (real_validation.cpp:4718, :4935). A second run exits 3 and sends nothing. The reserve build has the same lock, and research refused a lock change on 2026-12-09.
- **Owner's words** (relayed verbatim by the PM, PM session, Thu Dec 10 ~09:00 EST): "Stay one at a time (Recommended)". "Two at once" is withdrawn.
- **Unchanged from A5:** A4-b, with `--session-output-tokens 32768` on every T2 song.
- **One stream.** T2 runs row by row through t2-order.txt, one song at a time, in whole 4-cell blocks. Once a block starts, its four rows run back to back with no other paid song between them.
- **Interleave.** T2 blocks may alternate with frozen-build MIDI batches, but only at block boundaries, never inside a block. Each T2 song logs its start and end times, and each block logs which MIDI batch came before it.
- **Spending limit.** C = S + W, where S is the reserve share's spent amount read at launch (pending is 0 with one stream) and W is that configuration's dry-run worst case. The binary's 100 USD reserve limit is the hard stop.
- **Key refusals.** A key refusal ends the song in flight, which is logged and not rerun. The key switches under the owner's automatic rule, and T2 resumes at the next row.
- **At the cut.** At most one incomplete block, listed and excluded from the paired analysis.
- **Wrapper v6.** Single stream, the row order of t2-order.txt, whole-block interleave only, 32768 on every song, and the A4 value set. It refuses any line that does not match its row.

**A7 (2026-12-10, research, before any T2 send): build, defaults record, test logs and wrapper pinned.**

- **Build.** chore/reserve-share-midi 8555d5e46 (from 854a9d5ec). It replaces A4's build line.
  - Binaries: MidiGenesis-out `reserve-build/8555d5e46/release`, 35 files. Research checked all 35 against bin-manifest.sha256 (sha256 daf66d19b4bd8de5742e80f395f3361ef7403e1f1f26ffd4a854af20379fdbed).
  - mg_qt_tests.exe sha256 44d35cd11ead4e056012c36d917cb5b61024876f9459899afb34dc9b90653ffb.
  - Label: "unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence".
- **`--session-output-tokens`.** Range 1024..65536; absent means 8192.
  - A bad value exits 2 before anything is written.
  - The value is recorded in result, dry-run and checkpoint, and a resume with a different value is refused.
  - Every other command refuses the option.
- **Defaults record.** defaults-identity/report.txt (sha256 6543614a…2c91) compares absent against explicit 8192 on mocks. Verdict: IDENTICAL.
  - Identical: requests, wire log, checkpoint answers, .mid/.mgproj/.mgl, index.csv and the final score_hash c18fde5b…3873e.
  - Allowed to differ, as listed: paths, timestamps, UUIDv7 ids, wall_ms, the run-folder name and the new `session_output_tokens` field.
  - Cross-build check: cross-build-854a9d5ec.txt (3427355…fc39) shows the same requests, wire log, .mid and score hash as 854a9d5ec with the option absent.
- **Test logs** (defaults-identity/, listed in defaults-identity.sha256):
  - qtest-slots.txt c773fc1c…59a6;
  - ctest-test_real_validation_connect.log 1617a4f2…3488;
  - ctest-targeted.log 8f32d062…7458 (360/360, 2 skipped as on the base).
  - Research re-hashed each file.
- **Wrapper v6.** C:/GIT/MidiGenesis-tmp/mwt2.sh, sha256 759b4d30f94523b74bea371624a10e15b50f13a59fa5454fda4b332edf939d3d. Research read it. It allows aisong only, on the 44d35cd1 binary. It checks:
  - t2-order.txt (7438a6cc…) and t2-briefs-12.txt (ac89bd40…);
  - an exact row match: brief id and text, seed, 400/1500, 4/8;
  - `--session-output-tokens` exactly 32768;
  - effort high, duration 180, timeout 600, share reserve;
  - the option allowlist;
  - one stream in file order through t2-state.txt;
  - C <= min(S + W, 100.00).
- **No-send tests.** mwt2-tests.txt (2e477d54…2cef): 14 refusal cases, all rc 97.
- **Still before the first send:**
  - the block driver's sha256, reviewed by research. It must run whole blocks, log per-song times and the preceding MIDI batch, apply key switching and the 6.00 per-song alarm, and stop at Sat 22:30;
  - the lead's deviation item 43 on main with the owner's words;
  - row 1's logged dry-run W.

**A8 (2026-12-10 ~10:30 EST, research, before any T2 send): block driver pinned.** C:/GIT/MidiGenesis-tmp/t2run.sh,
sha256 068667a9789b4b7b422c7c7c96a407e162826334bbfd52b9be4156c8fa88e059, read in full by research. It checks mwt2.sh
759b4d30 at start; runs whole blocks of t2-order.txt in file order, one song at a time; logs the preceding MIDI batch
per block and start and end per song; per row reads reserve S, takes the dry-run W through mwt2, applies the 800-window
credit gate with ring-gap.txt, and sends with C = min(S + W, 100.00); pauses with exit 6 when a song's charge exceeds
6.00 USD; on a key refusal logs the song, does not rerun it, switches key under ks.sh and continues (A6); logs rc 3 and
continues; ends the study at reserve 100.00; stops on any other rc; starts no song after Sat 2026-12-12 22:30 EST and
logs a cut block as incomplete with its row count. spend-total is read with the frozen bin-root mg_qt_tests only.
Notes, not conditions: (a) restarting a block that was cut part-way starts at its first row, which mwt2's order check
refuses (nothing is sent; the driver stops); resuming a cut block therefore needs a first-row argument, added as a new
driver sha reviewed by research, or the lead runs the remaining rows by hand through mwt2. (b) The credit-gate failure
message says "next R-block first"; there are no R-blocks left, so read it as "stop and report". Placement after T1b L1
and before M5a is accepted. Remaining before row 1: item 43 on main with the owner's words given in the lead session
and this protocol's sha256 after A8; row 1's logged dry-run W.
