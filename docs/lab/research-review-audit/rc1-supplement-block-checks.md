# RC1 supplement: per-block checks by research (R-1..R-6)

Status: research checklist, written 2026-12-09 before any supplement call. No supplement output existed when it was
written, and none was read. It changes nothing in the protocol.

## 0. Scope and sources

- Protocol: `docs/lab/research-review-audit/rc1-supplement-spend-plan.md` at 943095e2f (blob sha256 0802454d...),
  §3 (ranked package) and §4 (cap-stop rule). R-k is rank k of §3.
- `docs/lab/paper/v2/rp031-stage1-commands.md`: the fixed values and model-pinning ruling (Step 1 line 1 ruling), the
  stage 2 guards, the rc 3 rule (1386e257b), the truncated-answer ruling (fcb838c67) and the supplement hand-over
  order (791c068f9).
- Frozen binary manifest: `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt` at cddd8b152. Its
  mg_qt_tests line is `379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741  37836288  mg_qt_tests.exe`.
- The R-1 bench line as approved (section 2).

Roles. The lead runs every line. Research checks the lead's evidence after each block: room log lines, spend-total
before and after, provenance, manifest and hashes. Research never reads a music outcome for any decision: no MIDI,
no MGL plan, no song, no adherence, metric, score or rank. It hashes and lists files only (section 5).

Wording note. The hand-over section says the lead runs the lines "as in the protocol's section 5 table". The rows
are in §3; §5 is the owner question. Research reads it as §3. This changes no flag.

## 1. Once, before R-1 (fit log)

These are checked once. They are not counted in the per-block checks.

| Id | Check | Pass condition |
|---|---|---|
| F1 | S0 | Read from `RV spend-total` after stage 2 closes (C2 and the variance block included), with nothing in flight. S0 = research spent + reserved. |
| F2 | R0 and CAPS | R0 = min(370.00, 499.00 - S0). CAPS = S0 + R0, at most 499.00. Both logged before the first R-1 call. |
| F3 | Included ranks | The longest prefix of §3 whose cumulative planned cost plus the reserve (50.00, or 10.00 if R0 < 71.55) fits R0. A partly fitting block is cut to the largest n in brief order from P001. Logged before R-1. |
| F4 | Allocations | Each included block's allocation is logged: R-1 21.55; R-2 29.66 (A-low 9.89, A-high 19.77); R-3 46.17; R-4 138.51 (C-low 46.17, C-high 92.34); R-5 49.23; R-6 23.09; or the cut figure. |
| F5 | Protocol hash | The run notes cite the protocol at 943095e2f with blob sha256 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205. No later deviation row exists, or each one is dated before the line it governs. |
| F6 | Lines checked | Research has compared every planned line with section 2, flag by flag, and sent "lines checked" to the lead and PM. |

## 2. Expected lines

Fixed symbols: `RV` and `W` as in rp031-stage1-commands.md (frozen mg_qt_tests real_validation at 3190b5597; W =
the freeze-mg769 worktree). `OS` = `C:/GIT/MidiGenesis-out/rc1-supp`. `CAPS` = the F2 value, the same on every line.

Every paid line carries exactly: `--provider claude --model claude-opus-5-5 --share research --cap CAPS --timeout 600
--repo W --effort <e> --checkpoint <fresh> --keep-copy OS/songs --out <block folder>`. Aisong lines also carry
`--work <fresh folder>`. No paid line carries `--dry-run`. No `connect` line is run (Step 1 line 1 ruling).

R-1 (approved):

```
RV bench --provider claude --model claude-opus-5-5 --share research --cap CAPS --timeout 600 --repo W --effort medium --arms claude-tools --prompts 30 --seeds 2,3,4 --repairs 1 --tool-iterations 2 --a4 no --checkpoint OS/R1-B2B4/checkpoint.jsonl --keep-copy OS/songs --out OS/R1-B2B4
```

R-2 to R-6 below are derived from the §3 rows and the R-1 pattern. Folder names are research's proposal. Before each
block research compares the lead's line with this list. A differing §3 flag or value is a STOP. A differing folder
name is noted only.

```
R-2  RV bench ... --effort low  --arms claude-direct-mgl --prompts 30 --seeds 1 --repairs 1 --a4 no --checkpoint OS/R2-A-low/checkpoint.jsonl --keep-copy OS/songs --out OS/R2-A-low
R-2  RV bench ... --effort high --arms claude-direct-mgl --prompts 6  --seeds 1 --repairs 1 --a4 no --checkpoint OS/R2-A-high/checkpoint.jsonl --keep-copy OS/songs --out OS/R2-A-high-n6
     (re-size recorded here: section 3, E2)
R-2  RV bench ... --effort high --arms claude-direct-mgl --prompts N  --seeds 1 --repairs 1 --a4 no --checkpoint OS/R2-A-high/checkpoint.jsonl --keep-copy OS/songs --out OS/R2-A-high
R-3  RV aisong ... --effort medium --brief-id P0nn --hints yes --seed 1 --checkpoint OS/R3-C3-P0nn/checkpoint.jsonl --keep-copy OS/songs --out OS/R3-C3-P0nn --work OS/R3-C3-P0nn-work
R-4  RV aisong ... --effort low|high --brief-id P0nn --hints yes --seed 1 --checkpoint OS/R4-C<e>-P0nn/checkpoint.jsonl --keep-copy OS/songs --out OS/R4-C<e>-P0nn --work OS/R4-C<e>-P0nn-work
R-5  RV bench ... --effort medium --arms claude-direct-mgl --prompts 30 --seeds 11,12,13,14,15,16,17,18,19,20 --repairs 0 --a4 no --checkpoint OS/R5-D2/checkpoint.jsonl --keep-copy OS/songs --out OS/R5-D2
     then offline, 0 USD: studio lab rank --ranker composite over each brief's 10 plans, out OS/R5-D2-rank
R-6  RV aisong ... --effort medium --brief-id P0nn --hints yes --seed 1 --checkpoint OS/R6-C4-P0nn/checkpoint.jsonl --keep-copy OS/songs --out OS/R6-C4-P0nn --work OS/R6-C4-P0nn-work   (P001-P015 only)
```

`...` stands for `--provider claude --model claude-opus-5-5 --share research --cap CAPS --timeout 600 --repo W`.
A-high is split at 6 cells because §4 item 4 needs the re-size before cell 7. One 30-cell A-high line cannot meet
that rule, so it is a STOP at E2. The second A-high line replays the first 6 cells from the same checkpoint at 0 USD.

## 3. Checks per block

### 3.1 Common checks (every block)

| Id | Check | Pass condition |
|---|---|---|
| K01 | Command line | Each line run equals its section 2 line after substituting RV, W, OS and CAPS: the same flags, the same values, no flag added or missing. CAPS equals F2. Brief ids, prompts and seeds equal the §3 row or the logged cut. |
| K02 | rc | Bench: rc 0 on every line. Aisong: rc 0, or rc 3 only when all of 1386e257b hold: `plan.status` "refused"; replay refused, uncertain and dispatched_without_result all 0; every dispatch and result names claude-opus-5-5; no offline fallback. Any other rc (rc 2 included) stops the line. |
| K03 | Model pin | Every dispatch and every response in the wire log names claude-opus-5-5. Check C2 is "ok" on every line. No not_run / provenance_mismatch. No other provider, model or route. |
| K04 | Replay and uncertain | Replay refused 0. Uncertain 0. Dispatched-without-result 0. Replayed equals the expected count: 0 on a fresh checkpoint, 6 on the second A-high line. |
| K05 | Cell count | Cells run + failed (rc 3 under K02) + "not run (cap)" + "not started (room)" = expected n, or the cut logged in F3 or E2. Expected n: R-1 90; R-2 30 + 30; R-3 30; R-4 30 + 30; R-5 300; R-6 15. Each cell is listed once. |
| K06 | Spend | Spend delta = research spent after - spent before, both from `RV spend-total`. It equals the sum of the charged cell costs in the lead's evidence, to 0.000001 per cell. Spent + reserved after is at most CAPS. Block spend is at most its allocation (F4); any overrun is on cells already started and fits the remaining reserve. |
| K07 | Ring reserved | `RV spend-total` after the block shows reserved 0 for the research share and no reserved amount for the finished line. |
| K08 | Lock free and order | The block started only after the previous block's "lock free" line (time stated) and a `RV spend-total` read that shows no reserved amount for the previous block (for R-1, the previous block is stage 2). The block's own "lock free" line exists with a time after its last response. The next block started after it. Order (2026-12-09): stage 2, then R-1, R-2, R-3, R-4, R-5, R-6 back to back with no MIDI block between them, then the quiet window, then M0-M5, or a logged give-over. No M-k started between two R blocks. After R-6, the lead's "R-6 ended" line and research's "research quiet" line come before the quiet window opens. ~~Earlier (before 2026-12-09): The block started only after the previous side's "lock free" line (time stated) and a zero-reserved spend-total read. The block's own "lock free" line exists with a time after its last response. The next block (M-k or R-k+1) started after it. Order follows R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5, or a logged give-over.~~ |
| K09 | Binary | The binary sha256 the lead logs for the window equals 379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741, size 37836288, as in the cddd8b152 manifest. The lead's whole-folder compare against the manifest (46 files) for that window reports no difference. |
| K10 | Songs index | Every index.csv entry has a sha256 that re-checks with `cmake -E sha256sum` (section 5). No mismatch. No file named in the index is missing. Every path stays under OS. |
| K11 | Run records | The sha256 of each result.json, wire log, checkpoint and index.csv that research computes equals the value the lead logs. |
| K12 | Fresh, no resend | Each checkpoint and `--work` folder did not exist before its line (except the second A-high line's shared checkpoint). No cell or brief appears twice. Nothing was resent. |
| K13 | Time stops | Every bench line started before Sat 2026-12-12 22:00 EST. Every aisong brief started before 22:30 EST. No dispatch after 23:59 EST. |
| K14 | Quiet windows | No line of the block, and no dispatch, falls inside the logged quiet window (E06, E29, E41, E46, E49; E29 confirmed back in by the PM 2026-12-09 after deviation item 42). The five quiet entries ran in a hand-over gap with no paid line in flight, after research's "research quiet". Replaced 2026-12-10: see "## Record", XC-38 (K14 replacement row; six runs on Sunday). |
| K15 | Research stayed blind | Research ran only the section 5 commands. It opened no .mid, .mgl, plan, song, adherence, metric or rank file, and read only the path and sha256 columns of index.csv. |

Order note (2026-12-09, owner via PM). New paid-lane order: RP-031 stage 2, then R-1..R-6 back to back with no MIDI
block between them, then the quiet window (E06, E29, E41, E46, E49 in one gap with no paid line in flight), then MIDI
M0-M5, leftover and reserve. The 35 non-quiet offline entries run beside the evidence lane (count as of 2026-12-09: 35 non-quiet, of which the 11 corpus entries ran only after deviation item 42). This replaces the
interleaved order in K08 and the "M-k" steps in section 7 and T3: after R-k the next block is R-k+1, and after R-6
the quiet window. K08 checks this order. A deviation row for it is proposed to the owner, not yet on main.
Applied on 2026-12-09 to K08, section 7 (new steps 7.0 and the PASS and STOP messages) and templates T1 to T5; T6
added. Each change keeps
the earlier text beside it as an "Earlier (before 2026-12-09)" line.

"Experiments done" (research, before Round 8 merges into main; full text in the X06 checklist, "Experiments done
gate"): (1) stage 2, R-1..R-6 and all 40 RC1 offline entries recorded; (2) every evidence block-end commit and offline
record saved to MidiGenesis-out with its sha256 index, holdout path check 0; (3) an evidence spend snapshot
(`spend-total` plus per-line wire sums); (4) a custody snapshot (bin-root against cddd8b152, every evidence run folder
against its MANIFEST); (5) research's written verdict on a SHA. No merge, gate or build inside the quiet window.

### 3.2 Block-specific checks

| Id | Applies to | Check | Pass condition |
|---|---|---|---|
| E1 | R-2, R-4 | Effort dry run | Before the block's first paid call, a `bench --dry-run yes` (R-2) or `aisong --dry-run yes` (R-4) on the frozen binary accepted `--effort low` and `--effort high`, sent nothing and moved spend by 0. Never `fullsong --dry-run`. |
| E2 | R-2 (A-high), R-4 (C-low, C-high) | 6-brief re-size | After the first 6 cells (A-high) or briefs (C-low, C-high), the lead logged m6 = the largest charged cost among them, and n = min(30, floor(allocation / (2 x m6))), never below 6. The log time is before the first dispatch of cell or brief 7. The rest of the sub-block ran to n, in order from P007. A-low has no re-size. |
| S1 | R-3, R-4, R-6 | Per-brief room | Before every brief, with nothing in flight, the lead logged room = CAPS - spent - reserved, the threshold and the decision. Threshold = 2 x the largest charged brief cost so far in that block (failed briefs included), or 5.00 before the first medium or low brief and 10.00 before the first high brief. In R-4 a per-effort maximum or the larger block-wide maximum both pass; a lower threshold fails. The first brief with room below the threshold stops the block, and the rest are "not started (room)". |
| S2 | R-3, R-4, R-6 | Truncated answers | Role results with ok=false or stop_reason max_tokens are counted per brief in the log as a number only (fcb838c67). They are not a stop and do not change the cell. Their cost counts. |
| S3 | R-3, R-4, R-6 | One process per brief | Briefs ran one process at a time, each with its own `--out`, `--checkpoint` and `--work`. No two aisong processes overlap in time. |
| S4 | R-4 | Effort order | The low/high order per brief was logged before the first R-4 call and alternates by brief. The run followed it. |
| D1 | R-5 | Offline rank | `studio lab rank --ranker composite` ran after the paid line, on the frozen build, offline. Spend-total is unchanged across it. Research hashes and lists its output only. |

### 3.3 Check count per block

| Block | Type | Checks |
|---|---|---|
| R-1 | bench, fixed effort | K01-K15 = 15 |
| R-2 | bench, effort low and high | K01-K15, E1, E2 = 17 |
| R-3 | aisong, medium | K01-K15, S1, S2, S3 = 18 |
| R-4 | aisong, effort low and high | K01-K15, E1, E2, S1, S2, S3, S4 = 21 |
| R-5 | bench k = 10 plus offline rank | K01-K15, D1 = 16 |
| R-6 | aisong, medium, P001-P015 | K01-K15, S1, S2, S3 = 18 |

## 4. Evidence research needs from the lead, per block

- Every line as run, with start and end time (EST) and rc.
- `RV spend-total` before the first call and after the last response: spent and reserved per share.
- Charged cost per cell or brief, and their sum.
- Check C2 per line; the checkpoint summary (replayed, refused, uncertain, dispatched_without_result); fallback used
  yes/no; for rc 3 the `plan.status` value.
- The cell tally of K05.
- The binary sha256 and the manifest compare for the window.
- The sha256 of each result.json, wire log, checkpoint and index.csv.
- The "lock free" lines on both sides of the block, with times.
- R-2 and R-4: the dry-run result and the E2 re-size line. R-3, R-4 and R-6: every S1 room line and the S2 counts.
  R-4: the S4 order. R-5: the rank line and spend-total around it.
- The quiet-window times in force.

## 5. Read-only commands research may run

Git Bash. Only inside `C:/GIT/MidiGenesis-out/rc1-supp/<block>`. Never outside it, never at a parent folder, never
under out/ of the repository, and never out/r6-holdout or the holdout backup. None of these commands runs inside a
quiet window. They open no file content except the path and sha256 columns of index.csv.

Set the folder (one per line run; aisong blocks have one folder per brief, named by brief id, never by a glob):

```
B=C:/GIT/MidiGenesis-out/rc1-supp/R1-B2B4
```

List files with size and time:

```
find "$B" -type f -printf '%TY-%Tm-%Td %TH:%TM:%TS  %s  %P\n' | sort -k3
```

Hash every file in the folder (K11):

```
find "$B" -type f -print0 | sort -z | xargs -0 cmake -E sha256sum
```

Hash the run records only:

```
cmake -E sha256sum "$B/result.json" "$B/checkpoint.jsonl" "$B/index.csv"
```

(add the wire log file by the name the lead logs.)

Re-check index.csv (K10). It prints only OK or MISMATCH and the path. Relative paths are taken from the folder that
holds index.csv. A path outside OS or naming r6-holdout is refused, not hashed.

```
awk -F, 'NR==1{for(i=1;i<=NF;i++){if($i=="path")p=i;if($i=="sha256")h=i};next}{print $h" "$p}' "$B/index.csv" |
while read -r h p; do
  case "$p" in /*|[A-Za-z]:*) f="$p" ;; *) f="$B/$p" ;; esac
  case "$f" in *r6-holdout*|*holdout-backup*) echo "REFUSED $p"; continue ;; esac
  case "$f" in C:/GIT/MidiGenesis-out/rc1-supp/*) ;; *) echo "REFUSED $p"; continue ;; esac
  a=$(cmake -E sha256sum "$f" 2>/dev/null | cut -d' ' -f1)
  [ "$a" = "$h" ] && echo "OK $p" || echo "MISMATCH $p"
done
```

Aisong blocks, one brief folder at a time (R-3 shown; R-6 stops at P015):

```
for n in $(seq -w 1 30); do B=C:/GIT/MidiGenesis-out/rc1-supp/R3-C3-P0$n; find "$B" -type f -print0 | sort -z | xargs -0 cmake -E sha256sum; done
```

Manifest line for K09, from the repository:

```
git -C C:/GIT/MidiGenesis/.claude/worktrees/research-paper show cddd8b152:docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt | grep ' mg_qt_tests.exe$'
```

Open item. Every line writes `--keep-copy OS/songs`, which sits beside the block folders, not inside one. Research
hashes files under `OS/songs` only after the PM confirms that the stage-check authorization covers that folder. Until
then K10 for those files is not passed, and research says so in its status line.

## 6. Status line template (one per block, in the run notes)

```
R-k <block> | PASS | <n>/<n> checks (K01-K15[, E1, E2, S1-S4, D1]) | spend before <spent+reserved> after <spent+reserved> delta <d> = cells <sum> | reserved after 0 | cells <run>/<failed>/<not run cap>/<not started room> of <n> | lock free <hh:mm EST> | index.csv sha256 <h> | research <yyyy-mm-dd hh:mm EST>
R-k <block> | STOP | check <Id>: <reason in one line> | evidence <log line, file or hash> | nothing resent | research <yyyy-mm-dd hh:mm EST>
```

## 7. Messages research sends

### 7.0 Steps in order (2026-12-09)

1. Stage 2 closes. Before R-1 the lead sends, in one message: the stage-2 close numbers (XC-02a); S0, with research
   spent and the whole ring's printed reserved both shown; R0; the fit log (F1-F4); and R-1's exact lines.
2. Research checks F1-F6 and sends T2. R-1 starts only after T2 says "R-1 may start".
3. R-1 runs. The lead sends R-1's evidence (section 4), its "lock free" line and `RV spend-total` after. Research
   checks and sends T3.
4. Between blocks. The next R block starts only once `RV spend-total` shows no reserved amount for the finished block.
   Each block has its own "lock free" line with its time. R-2 to R-6 follow back to back, each as in step 3. No MIDI
   block runs between them.
5. After R-6. The lead says "R-6 ended". Research sends T3 for R-6 and T4 (released room). Research stops its agents
   and sends "research quiet" with its sha (T1).
6. The quiet window runs on Sunday: E06, E29, E41, E46 and E49, then E15 attempt 4, with nothing else on the machine. The lead reports "window closed".
   Research sends T5.
7. MIDI M0-M5, leftover and reserve follow, after the window closes.
8. Once the "experiments done" items hold, research sends T6 (its verdict with a sha). The first Round 8 merge into
   main waits for it.

Earlier (before 2026-12-09): the steps interleaved one MIDI block after each research block (R-1, M0, R-2, M1, R-3,
M2, R-4, M3, R-5, M4, R-6, M5), and the quiet window took any hand-over gap.

To the lead and PM, on PASS:

> Research block check R-k (<block>): PASS, <n>/<n> checks. Spend <before> to <after>, delta <d>, equal to the
> charged cells. Reserved after: 0. Lock free seen at <hh:mm EST>; spend-total shows no reserved amount for R-k.
> <R-(k+1) may start. | After R-6: no further R block; research waits for the lead's "R-6 ended", then sends
> "research quiet".> Research listed and hashed files only and read no music outcome.

Earlier (before 2026-12-09): "> Research block check R-k (<block>): PASS, <n>/<n> checks. Spend <before> to <after>,
delta <d>, equal to the charged cells. Reserved after: 0. Lock free seen at <hh:mm EST>. The next block in the order
may start. Research listed and hashed files only and read no music outcome."

To the lead and PM, on STOP:

> Research block check R-k (<block>): STOP at <Id>: <reason>. Evidence: <log line, file, hash>. Under §4 item 7 the
> line stops and nothing is resent. No further research block starts until the PM rules. <If K07 or K08 failed: the
> ring is not free, so no next block starts either: not R-(k+1), and after R-6 not the quiet window.> Research listed
> and hashed files only and read no music outcome.

Earlier (before 2026-12-09): "<If K07 or K08 failed: the ring is not free, so M-k does not start either.>"

When research holds a block only for the `OS/songs` open item:

> Research block check R-k (<block>): all other checks pass; K10 for OS/songs waits for the PM's confirmation that the
> stage-check authorization covers that folder. Not yet PASS.

## Research rulings on the open points (2026-12-09)

1. R-2..R-6 lines here are research's derivation. The lead's lines govern once checked; a flag or value difference
   is a STOP until resolved, a folder-name difference is noted only.
2. The A-high and C effort blocks run as a 6-cell (or 6-brief) first line, then the re-sized rest on the same
   checkpoint, so the re-size is computed before cell 7. Agreed with the lead before R-2.
3. Hash-only checks of rc1-supp/songs (the shared keep-copy index) are part of the supplement stage checks and are
   covered: list and sha256 only, never reading music content for any decision, never any other folder.
4. The hand-over record's "section 5 table" means the protocol's section 3 table; corrected by an appended note in
   rp031-stage1-commands.md.
5. Interpretations confirmed: re-size n = min(30, floor(allocation / (2 x m6))), never below 6; allocations from
   the section 3 planning figures (A-low 9.89, A-high 19.77, C-low 46.17, C-high 92.34); for R-4 the room check
   uses the larger of the per-level and block-wide maxima.

## Message templates (2026-12-09)

Ready to send during the RC1 run window. Sender: the research session. To: the lead. Cc: the PM. Fill every
`{placeholder}`; leave no brace in a sent message. Times are EST. Figures are copied from `RV spend-total` and the
lead's evidence (section 4), never estimated. Sources: X06 checklist XC-01 to XC-05 (XC-03 for the released-room
fields); the spend plan §4 at 943095e2f; the disclosure register's last two sections and experiments.md rule D for
the quiet window; deviation item 37 on main for the released room.

### T1. "research quiet" (XC-01)

Send after the lead says "R-6 ended" (R-6's "lock free" line, spend-total with no reserved amount for R-6, no paid
line in flight) and after research has stopped its agents.

Earlier (before 2026-12-09): "Send after the lead reports a hand-over gap is coming (last side's "lock free" line, no
paid line in flight)."

> From research to the lead, cc PM. Research quiet at {yyyy-mm-dd hh:mm} EST, research/paper at {sha}.
> R-6 ended at {hh:mm} EST (the lead's line). Research agents stopped: {all, none were running | list}.
> From now on research runs nothing on this machine: no research agent, no build, no ctest, no build or test token,
> no gate, no hashing and no `find`. Research holds no token.
> The window is for the five quiet entries E06, E29, E41, E46 and E49, in matrix order, then E15 attempt 4, each in its own fresh
> process and output folder. It needs no paid line in flight, no gate, no build and no agents (rule D).
> Research stays quiet until the lead reports the window closed. A broken window is disclosed, never rerun.

### T2. Fit-log acknowledgement, before R-1 (XC-02b, F1-F6)

Send after the lead's pre-R-1 message (section 7.0 step 1): stage-2 close numbers, S0, R0, the fit log and R-1's
exact lines.

> From research to the lead, cc PM. Fit log check before R-1: {PASS | STOP at F{n}: <reason>} at {hh:mm} EST.
> Lead's pre-R-1 message received at {hh:mm} EST: stage-2 close numbers {yes | missing}; fit log {yes | missing};
> R-1 lines {yes | missing}.
> S0 = {research spent} + {whole ring's printed reserved} = {S0}, both shown (spend-total after stage 2, nothing in
> flight).
> R0 = min(370.00, 499.00 - S0) = {R0}. CAPS = S0 + R0 = {CAPS} (at most 499.00); the same on every line.
> Reserve: {50.00 | 10.00}. Included ranks: {R-1..R-k}{; R-j cut to n = <n> from P001 | ; none cut}.
> Allocations: {R-1 21.55; R-2 29.66 (A-low 9.89, A-high 19.77); R-3 46.17; R-4 138.51 (C-low 46.17, C-high 92.34);
> R-5 49.23; R-6 23.09 | the logged cut figures}.
> Protocol: rc1-supplement-spend-plan.md at 943095e2f, blob sha256
> 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205; later deviation rows: {none | item <n>, dated <t>}.
> Lines checked flag by flag against section 2: {yes | difference at <line>: <flag>}. {R-1 may start. | R-1 does not start.}

Earlier (before 2026-12-09), the S0 line: "> S0 = {spent} + {reserved} = {S0} (spend-total after stage 2, nothing in
flight)." The pre-R-1 lines (send condition, "Lead's pre-R-1 message received") are new.

### T3. Per-block result (XC-02c)

> From research to the lead, cc PM. Block check R-{k} ({block}): {PASS | STOP at {Id}: <reason in one line>} at
> {hh:mm} EST.
> Checks: {passed}/{n} ({15 | 17 | 18 | 21 | 16 | 18}). Spend delta {d} = charged cells {sum} (before {spent+reserved},
> after {spent+reserved}); reserved after {0}.
> Lock free: R-{k} at {hh:mm} EST. Spend-total at {hh:mm} EST shows no reserved amount for R-{k}.
> Holdout path count in rc1-supp/{block} and rc1-supp/songs: {0} (index.csv paths naming r6-holdout or the holdout
> backup, refused unhashed; any count above 0 is a STOP).
> {PASS: R-{k+1} may start. | PASS (R-6): no further R block; research waits for the lead's "R-6 ended", then sends
> T4 and "research quiet" (T1). | STOP: under §4 item 7 the line stops and nothing is resent; no further research
> block starts until the PM rules{; K07/K08 failed, so the ring is not free and no next block starts: not R-{k+1},
> and after R-6 not the quiet window}.}
> Research listed and hashed files only and read no music outcome.

Earlier (before 2026-12-09), the last decision line: "> {PASS: The next block in the order may start. | STOP: under §4
item 7 the line stops and nothing is resent; no further research block starts until the PM rules{; K07/K08 failed, so
M-k does not start either}.}" The "Lock free" line is new.

### T4. Released room (XC-03; deviation item 37)

> From research to the lead, cc PM. Research's last evidence line, R-{k} ({block}), ended at {yyyy-mm-dd hh:mm} EST.
> Every included block has a status line. Research evidence lines are over; no further research line will run.
> Research share from spend-total at {hh:mm}: spent {spent}, reserved {reserved} (must be 0). CAPS was {CAPS}.
> Room released to the MIDI lane under item 37: 499.00 - {spent} - {reserved} = {room} USD.
> Conditions still in force: `--share research`, never above 499.00; label "MIDI lane, owner reallocation of research
> share 2026-12-09, not evidence"; not an RC1 entry, not evidence, not pooled; one paid stream and the process lock;
> the route's hard stop, 23:59 Sat 2026-12-12 EST.
> The unfrozen reserve-share build may spend from now (item 37, part 2), outside the frozen bin-root, with its own
> manifest and label "unfrozen build <sha>, MIDI lane". No RC1 line may use it.
> Order (2026-12-09): the quiet window runs first; MIDI M0 starts only after the lead reports "window closed".

The order line is new (2026-12-09). Send T4 after R-6's T3 and before T1.

### T5. Window closed acknowledgement (XC-01 end)

> From research to the lead, cc PM. Received "window closed" at {hh:mm} EST (window opened {hh:mm}).
> Research ran nothing between "research quiet" at {hh:mm} and now: no agent, build, ctest, token, gate, hash or `find`.
> Research resumes its read-only checks now; the next is {experiments-done check (T6) | XC-04 merge | none pending}.
> The MIDI lane continues.
> For the operator record and the K-QW sheets: {all six quiet-window runs ran | window broken at <hh:mm>
> by <cause>; disclosed, not rerun}.

Earlier (before 2026-12-09): "> Research resumes its read-only checks now; the next is {block check R-k | XC-04 merge
| none pending}." (No R block follows the window in the new order.) The "MIDI M0" line is new.

### T6. "Experiments done" verdict (X06 checklist, "Experiments done gate")

Send once all five items hold. The first Round 8 merge into main waits for this message. A "not yet" verdict names
the item that is open.

> From research to the lead, cc PM. Experiments done: {YES | NOT YET, open: item <n>} at {yyyy-mm-dd hh:mm} EST,
> research/paper at {sha}.
> 1. Recorded: stage 2 {yes}; R-1..R-6 {all six have a status line | list}; RC1 offline entries {40 of 40 | n of 40}.
> 2. Records saved to MidiGenesis-out with a sha256 index: every evidence block-end commit and offline record {yes |
>    missing: <list>}; MidiGenesis-out commit {sha}. Holdout path check: {0} (any count above 0 is NOT YET).
> 3. Evidence spend snapshot: `spend-total` at {hh:mm} EST, research spent {spent}, reserved {reserved}; wire-log sum
>    per evidence line: RP-031 {x}, stage 2 {x}, R-1 {x} ... R-6 {x}; equal to spend-total {yes | no: <line>}.
> 4. Custody snapshot: bin-root against cddd8b152 {46 of 46 equal, 0 extra, 0 missing | difference: <file>}; every
>    evidence run folder against its MANIFEST {all equal | difference: <folder>}.
> 5. This verdict, on the sha above. "Before" items cited: XC-01, XC-02a/b/c, XC-03, XC-04, XC-05, XC-06, XC-08
>    (snapshot), XC-10 (snapshot): {all met | open: <ids>}.
> No merge, gate or build ran inside the quiet window: {confirmed | broken at <hh:mm>, disclosed}.
> Research listed and hashed files only and read no music outcome.

## Standing GO (2026-12-09, about 23:10 EST)

Given to the PM after the owner's "there is now exactly 800 left accross the keys 2 to 5, try to spend it all before
the deadline" (22:46 EST), so the lane does not wait on research overnight.

1. R-2 to R-6 run as written in section 2, through rv2.sh, each starting when the previous block's end check is
   clean: rc 0 (or rc 3 for a pre-ruled cause only); spend-total logged and the block inside its allocation plus the 50
   reserve; the share-vs-ring gap unchanged except for code-documented worst-case charges (real_validation.cpp:483-484
   at 3190b5597), each listed by run#; re-hash 46/46; model claude-opus-5-5 throughout, no new uncertain,
   dispatched-without-result or replay refusal, no fallback; "lock free" logged. E1, E2, S1, S3, S4 and D1 are logged
   by the lead before the step they guard and audited by research afterwards. Room stops (S1) and time stops (section
   4 item 6) are clean ends. Anything else is a STOP. A failed audit is disclosed, never re-run.
2. The quiet window starts when R-6's (or the last block's) end check is clean and "lock free" is logged. Research
   quiet (T1) starts automatically at that logged time and lasts until "window closed".
3. At "window closed", if R-6's end check was clean, the lead writes the research sentinel with exactly 499.00 (T4,
   given in advance). XC-04 stays open and does not block it.

### Amendment to the standing GO (owner's quiet-window decision)

Owner, verbatim via the PM session: "Move it after Sat (Recommended)" (the paid lane runs nonstop until Sat 23:59 EST;
the five quiet entries run Sunday with nothing else on the machine; Round 8's merge waits for them). Items 2 and 3
above change:

2. The quiet window starts Sunday, after the paid lane's last line has ended (or Sat 23:59 EST, whichever is later) and
   "lock free" is logged. Research quiet (T1) starts automatically at that logged time.
3. The sentinel (499.00) is written when R-6's end check is clean, not at "window closed".
4. Interleave: R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5, then the research leftover and the reserve. A
   MIDI batch starts only if the keys' remaining credit, less the batch's worst case, is at least the remaining
   R-block allocations at 2x plus 50; otherwise the next R-block goes first. M-lines need research's one-time flag
   check before M0; after that each M-batch starts under the same clean-end-check rule.

### Standing rule: automatic key switching (owner, 23:00 EST 2026-12-09)

Owner, verbatim via the PM session: "remember to automatically switch keys when you hit the spending lmit, i will not
be here overnight to authorize switching keys so you need to do this automatically, remember this and commit it to
claude". This makes research's earlier key-3/4/5 GO standing for every R-block and every M batch:

1. The ring's own rollover (credit_exhausted, key_cap_reached) is not a STOP.
2. On a provider usage-limit 400 the line ends; the lead caps that key at 0.01 USD with the frozen `studio keys caps`,
   re-hashes 46/46 and resumes the same line on its checkpoint and output folder. The refused request is not resent
   (uncertain_not_resent; its worst case is charged to the share by real_validation.cpp:483-484 at 3190b5597). An rc 3
   whose only cause is that refusal is a pre-ruled cause for the end check. In an aisong song the refused request may
   leave that song incomplete; it is logged, not rerun.
3. At most one refused request per key. Each switch is logged with its time, key label and the refused run#, and goes
   into the RC1 disclosure register addendum. If every key refuses, the lane stops.

## Record (2026-12-10): XC-02a/b/c, XC-03, XC-08 snapshot, XC-38

Sources: MidiGenesis-out (2b0788763) rc1-supp/endcheck-summary.txt (sha256
54529eef3bb367976fe022cc034e9fe6096869ad951f65be76abb0b13a246b23); rc1-supp/room.log (sha256
cb8abf0ab61569faf400049f1bab846a3aff354d44acf0c80261303a50a932b2, 401 lines); rp031/stage2/room.log end lines (sha256
b219b4337a1fd759b8d910c0156bd5999bd17c64128674918b6b9606bbbf1721); rc1-supp/songs/index.csv (cumulative over R-1..R-6,
sha256 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7, tracked since 235d633fa; no per-block copy
exists); K05 cell tallies from room.log start/end rc and plan.status tokens (aisong) and from cells.jsonl row counts,
distinct prompt-seed ids and usage_complete with the line rc and "fails" count (bench), never from cells.jsonl status;
the A2 reconciliation adopted in rulings 2026-12-10 §20.2; agents-1210b/b28 (stage 1 wire sum); agents-1210b/b62
(tallies and line checks; R-3 as ruled in §65). Reserved: the research share holds 0.137250 and the ring 0.130600 (ring
0.147432 after R-3 P010) from before stage 1. These are the pre-stage-1 holds of rulings §20.4 and §24, kept by the
no-resend rule. They are the one ruled exception to "reserved 0" in XC-02a, K07 and T4. Nothing else was reserved at
any block end.

### XC-02a, stage 1 and stage 2 close (rulings §20.1, §20.4, §24)

Stage 1 | PASS | 02-ab 17:34:37 -> 04-c-P006 18:14:50 EST 12-09, 8 run folders, key-1 only | 01-connect rc 3 (keyfile.path_empty, 0 Claude requests) and P001 attempt 1 rc 2 (nothing sent), both 0 USD | spent 59.320934 -> 68.556782, delta 9.235848 = wire 9.235848 (228 dispatched, 228 results, 228 ok, 0 without result, 0 uncertain not resent) | ring 59.097536 -> 68.333384, gap 0.223398 unchanged | reserved: pre-stage-1 holds only (ring 0.130600 unchanged) | agents-1210b/b28 | research 2026-12-10 12:39 EST
Stage 2 | PASS | ended 2026-12-09 22:18:02 EST (var-a rc 0, rp031/stage2/room.log:254) | c2 rc 3 P001, P009, P021, P025: plan refused, 0 under ITT (1386e257b) | spent 68.556782 -> 130.396822, delta 61.840040 = wire 61.840040 (§20.2) | reserved: pre-stage-1 holds only (§20.4, §24) | checks read from room.log end lines as ruled in §20.1 | research 2026-12-10 12:39 EST

### XC-02b, fit log before R-1 (rulings §20.3)

Fit log | PASS (T2) | sent 2026-12-09 22:21 EST, cited in rc1-supp/room.log 22:21:17 (room.log:1) | S0 130.396822 | R0 = min(370.00, 499.00 - S0) = 368.603178 | CAPS 499.00 | reserve 50.00 | ranks R-1..R-6, none cut (308.20 + 50 = 358.20 <= R0) | allocations as F4 | protocol 943095e2f, blob 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205 | research 2026-12-10 12:39 EST

### XC-02c, per-block checks R-1..R-6 (rulings §20.1, §20.2; §3b, §4, §2b; §65)

R-1 R1-B2B4 | PASS | 15/15 checks (K01-K15) | spent 130.396822 -> 138.981198 delta 8.584376 = wire 8.584376 | reserved after: pre-stage-1 holds only | cells 89 run / 1 failed (P022 s2, rc 3 under K02, usage-limit 400 on key-1, not resent) / 0 not run (cap) / 0 not started of 90 (room.log:3 seg1 64 incl. P022 s2; room.log:10 seg2 26; cells.jsonl 90 rows, 90 distinct prompt-seed cells, 1 with usage_complete false) | lock free 22:54:05 EST 12-09 (room.log:10, R-1 END CHECK CLEAN) | index.csv cumulative at R-6 end 4d979026…80d7 | key-1 -> key-2 once at P022 s2 (key-1 ring spent 135.753128, R1-B2B4.txt:64) | research 2026-12-10 12:39 EST
R-2 R2-A-low, R2-A-high-n6, R2-A-high | PASS | 17/17 checks (K01-K15, E1, E2) | spent 138.981198 -> 145.600990 delta 6.619792 = wire 6.619792 | reserved after: pre-stage-1 holds only | cells A-low 30 run / 0 failed / 0 not run (cap) / 0 not started of 30 (room.log:20 rc=0, :21 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30); A-high 30 / 0 / 0 / 0 of 30, n = 30 by E2 (room.log:26), of which 6 cells from the A-high-n6 line (room.log:24 rc=0, :25 fails 0; cells.jsonl 6 rows) replayed at 0 USD on the second line (room.log:29 rc=0, :30 fails 0; cells.jsonl 30 rows, 30 distinct, usage_complete 30/30; checkpoint 53 answers - wire 44 fresh dispatches = 9 replayed requests = n6's 9 dispatches) | lock free 23:24:13 EST 12-09 (room.log:31; END CLEAN 23:24:26, :32) | index.csv cumulative 4d979026…80d7 | research 2026-12-10 12:39 EST
R-3 R3-C3-P001..P030 | PASS | 18/18 checks (K01-K15, S1, S2, S3); K07 under amended K07 (15394c207): ring reserved +0.016832 tied to P010's listed 503 | spent 145.600990 -> 162.468310 delta 16.867320 = wire 16.867320 | reserved after: pre-stage-1 holds plus the P010 0.016832 | cells 28 rc 0 / 1 failed P017 (K02: rc=3 plan.status=refused, room.log:89, failed under ITT) / 1 route failure P010 (HTTP 503 on call 10, rc 3 with plan.status=proposed, room.log:63, :66, fails 1; not resent, :65-66; not a K02 refusal, so not counted failed under K05; the plan realised offline in the main analysis and a route failure in the route-completion rate, rulings §20.6) / 0 not run (cap) / 0 not started, 30 of 30 (room.log:35-135: 30 distinct start lines, 30 distinct end lines; rulings §65) | lock free 00:24:44 EST 12-10 (room.log:136; END CLEAN 00:24:46, :137) | index.csv cumulative 4d979026…80d7 | research 2026-12-10 12:39 EST
R-4 R4-Clow, R4-Chigh P001..P030 | PASS | 21/21 checks (K01-K15, E1, E2, S1-S4); C-low 11 plan-refused briefs failed under ITT (rulings §4) | spent 162.468310 -> 190.821654 delta 28.353344 = wire 28.353344 | reserved after: as R-3 | cells C-low 30/30 and C-high 30/30 attempted (room.log:341); C-low 19 run / 11 failed / 0 not run (cap) / 0 not started of 30 (room.log:148-339: 30 distinct starts and ends; 19 rc=0; rc=3 plan.status=refused for P002 :158, P004 :171, P007 :189, P011 :214, P012 :224, P013 :228, P015 :241, P019 :266, P022 :288, P023 :292, P024 :302, the list of rulings line 39); C-high 30 run / 0 / 0 / 0 of 30 (room.log:151-336: 30 distinct starts and ends, all rc=0) | lock free 04:15:10 EST 12-10 (room.log:340; END CLEAN 04:15:12, :341) | index.csv cumulative 4d979026…80d7 | research 2026-12-10 12:39 EST
R-5 R5-D2 + R5-D2-rank | PASS | 16/16 checks (K01-K15, D1; D1 audited 08:27:51-08:27:54 EST 12-10, rulings §3b) | spent 190.821654 -> 211.016974 delta 20.195320 = wire 20.195320 | reserved after: as R-3 | cells 300 run / 0 failed / 0 not run (cap) / 0 not started of 300 (room.log:344 start 04:15:15, :345 end rc=0 05:59:04, :346 fails 0; cells.jsonl 300 rows, 300 distinct prompt-seed cells, usage_complete 300/300; wire 300 dispatch / 300 result) | lock free 05:59:05 EST 12-10 after the paid line (room.log:347; D1 rank offline afterwards) | index.csv cumulative 4d979026…80d7 | open evidence item: D1 binary hash and exact command line from the lead (§20.9 (c), REG open 2); changes no check | research 2026-12-10 12:39 EST
R-6 R6-C4-P001..P015 | PASS | 18/18 checks (K01-K15, S1, S2, S3; rulings §2b) | spent 211.016974 -> 219.371478 delta 8.354504 = wire 8.354504 | reserved after: as R-3 | cells 14 run / 1 failed (P001 rc=3 plan.status=refused, room.log:353, failed under ITT) / 0 not run (cap) / 0 not started of 15 (room.log:352-396: 15 distinct starts and ends, 14 rc=0; last end P015 rc=0 06:23:03, :396) | lock free 06:23:04 EST 12-10 (room.log:397; END CLEAN 06:23:07, re-hash 46/46, :398) | index.csv 4d979026cf305de1fec3037f4f80f06aab197a32fe30eaec8dc0636820a480d7 | research 2026-12-10 12:39 EST

K14 for every block: R-1..R-6 all ended before the quiet window, which is on Sunday after the paid lane's last line
(BLK standing-GO amendment; rulings §37). No block line can fall inside it. K14's wording is replaced below (XC-38).

### XC-03, released room and "last evidence line has ended" (rulings §2b, §20.2, §24)

XC-03 | DONE | research's last evidence line, R-6 (R6-C4-P001..P015), ended 2026-12-10 06:23:03 EST (room.log:396) | spend-total R6-C4-P015-spend-after.json (sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | CAPS 499.00 | room released under deviation item 37: 499.00 - 219.371478 - 0.137250 = 279.491272 USD (replaces 279.628522, §2b) | sentinel 499.00 written 08:22:19 EST (room.log:401) | research share unchanged at 219.371478 at 11:53:04 EST 12-10 (midi/M6a/after-lofi-1-s8.json) | RR (item 45), T1b (item 44), T2 (item 43) and lane O are exploratory, not evidence lines, and reopen no evidence line | research 2026-12-10 12:39 EST

### XC-08 snapshot, evidence spend (rulings §20.2, §62; A2 sections 2-3)

XC-08 snapshot | evidence half at R-6 end, 2026-12-10 06:23:03 EST (R6-C4-P015-spend-after.json, sha256 90f353ce…1361): research spent 219.371478, reserved 0.137250 (pre-stage-1 holds, §24) | wire-log charged_usd per evidence line: RP-031 stage 1 9.235848 (spent 59.320934 -> 68.556782, delta = wire, 228/228/228, 0 without result, 0 uncertain not resent; agents-1210b/b28) | stage 2 61.840040 | R-1 8.584376 | R-2 6.619792 | R-3 16.867320 | R-4 28.353344 | R-5 20.195320 | R-6 8.354504 (A2, §20.2) | R-1..R-6 88.974656 against 308.20 + 50 | stage 1 + stage 2 + R-1..R-6 = 160.050544 = 219.371478 - 59.320934 | delta minus wire 0.000000 on every block and run folder | equal to spend-total: yes | now, each share from the build that knows it (§62): research and engineering from the frozen 3190b5597 spend-total at 2026-12-10 11:53:04 EST (MidiGenesis-out 2b0788763, midi/M6a/after-lofi-1-s8.json sha256 3db77aa87f623f9482b72e5dc4c19f9b287e2b9abb954e4482a99f026cea2e3e): research unchanged at 219.371478 / 0.137250, engineering 116.212772; reserve from the reserve-build view, 23.534042 at T2's END (midi/T2/after-24-a2.json 11:49:51, sha256 71e4eeb058346a3acbf608bdf0ce5ca70d6ca8a6326490f6b6db9d80d17ec95c; the frozen view prints no reserve spent figure); ring (either build) spent 346.397344 reserved 0.147432, active key-3, rollovers 2 (key-1 135.753128 at R-1 P022 s2; key-2 192.399724, capped 192.42 at 10:55) | shares minus ring (reserve-build view at T2's END) 12.573516: pre-stage-1 gap 0.223398 (b28); evidence-lane growth 1.752356 (§20.5); 4.204130 T2 zero-token key-2 credit refusals (rows 3-24, 10:47:00-10:47:45, booked in the reserve share at worst case, not billed on the ring; §31 (c), §62); about 6.40 (6.393632 by subtraction) unreconciled, under review: the lead lists it per send in the reconciliation (§62); outside the evidence lines, so the evidence half is unaffected | MIDI lane (engineering and reserve shares; released research room after 08:22:19 EST, labelled not evidence), RR, T1b, T2 and O kept apart | research 2026-12-10 12:39 EST

### XC-38, quiet-window list (rulings §5, §37)

XC-38 | DONE | K14 (row below), T1, T5 and section 7.0 step 6 now name the Sunday window with six runs: E06, E29, E41, E46, E49, then E15 attempt 4; changed in this commit | E04 runs in the normal queue (operator.log 08:54:41; rulings §19, §37); the 11:30:14 "same HOLD (E29 E04)" line awaits the lead's one-line placement note (B49 C2) | research 2026-12-10 12:39 EST

K14 replacement row (replaces the §3.1 K14 row for every check from 2026-12-10; the §3.1 row stays as the earlier text):

| K14 | Quiet windows | No line of the block, and no dispatch, falls inside the logged quiet window. The window is on Sunday 2026-12-13. It opens after the paid lane's last line has ended (or Sat 2026-12-12 23:59 EST, whichever is later), "lock free" is logged and research's "research quiet" is sent. It holds six runs with nothing else on the machine: the five quiet entries E06, E29, E41, E46 and E49 (E29 confirmed back in by the PM 2026-12-09 after deviation item 42), then E15 attempt 4 (rulings 2026-12-10 §5, §37). A run that fails is recorded not_run with its cause and is not rerun in the window (§37). ~~Earlier (before 2026-12-10): The five quiet entries ran in a hand-over gap with no paid line in flight, after research's "research quiet".~~ |

Earlier wording, kept here because this commit changes it in place (rulings §37):
- 7.0 step 6, earlier (before 2026-12-10): "The quiet window runs: E06, E29, E41, E46 and E49, with no paid line in flight.
  The lead reports "window closed". Research sends T5."
- T1, earlier (before 2026-12-10): "The window is for the five quiet entries only: E06, E29, E41, E46 and E49, in matrix
  order, each in its own fresh process and output folder."
- T5, earlier (before 2026-12-10): "MIDI M0 may start now." and "{all five quiet entries ran in the window | window broken
  at <hh:mm> by <cause>; disclosed, not rerun}".
