# RP-031 = supplement stage 1: exact command lines (research, 2026-12-09)

The command lines below follow the registered texts and change nothing in them:
- `rp031-protocol.md` (sha256 f84834c5...), §§2-4;
- `paid-supplement-draft.md` (sha256 cbab5b65...), §4 stage 1 and §8 route parameters;
- deviation rows 32 (`--timeout 600`) and 33 (the margin, which applies to stage 2 only).

Flag names are checked against `tests/tools/real_validation.cpp` on origin/main. These are the cmdBench and cmdAiSong
options, the C15 share options (lines 4670-4711) and the C33 options.

## Fixed values

| Symbol | Value |
|---|---|
| `RV` | `C:/GIT/MidiGenesis/out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/release/mg_qt_tests.exe real_validation` (sha256 379ee276...), the frozen and hashed mg_qt_tests (FREEZE_TOOLS release, candidate 3190b5597); never a slot, gate or dev build. Before each paid window: C:/Qt/6.11.1/msvc2022_64/bin first on PATH, QT_QPA_PLATFORM=offscreen, TEMP/TMP outside every repository, and the Qt listing compared with the freeze-time one |
| `W` | `C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769`, detached at 3190b5597 (operator contract §8 item 1); `--repo W` |
| `O` | the run's output root outside W, e.g. `C:/GIT/MidiGenesis-out/rp031/<run-id>/`, one subfolder per command |
| `MODEL` | `claude-opus-5-5`, pinned by `connect --pin-model claude-opus-5-5` first; an unknown id is refused, never substituted |
| `CAP1` | the research share's **cumulative** spent at the start, from `RV spend-total`, **plus 40.00** (`--cap` is compared with the share's total spent, line 4872, so a bare `--cap 40` would refuse at once) |
| Briefs | P001-P006, the first six prompts of `docs/lab/engineering/protocol/prompts/tuning.json` (`--prompts 6`; aisong `--brief-id P00n --hints yes`) |
| k (arm D) | 10, fixed at registration (§8), unless the dry run below shows the registered rule gives another value; report it before any call |

Every paid line carries `--provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600
--repo W`, its own `--out`, a `--checkpoint` file in that out folder, and `--keep-copy O/songs`. Nothing is ever
resent. An uncertain request is `real.uncertain`, and its cell fails.

## Step 0: no-send checks (0 USD), in this order

```
RV spend-total
RV connect --pin-model claude-opus-5-5 --share research --preflight yes --out O/00-preflight
RV bench  --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --arms claude-direct-mgl,claude-tools --prompts 6 --seeds 1 --repairs 1 --tool-iterations 2 --a4 no --dry-run yes --out O/00-dry-ab
RV bench  --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --arms claude-direct-mgl --prompts 6 --seeds 1,2,3,4,5,6,7,8,9,10 --repairs 0 --a4 no --dry-run yes --out O/00-dry-d
RV aisong --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --brief-id P001 --hints yes --seed 1 --dry-run yes --out O/00-dry-c
```

The preflight rule (protocol §4): if 6 briefs x all arms at worst case exceed 40 USD, n is cut to the largest that
fits, by the registered rule, before any call. Write the resulting n and k in the run notes before step 1.

## Step 1: paid stage 1, blocks in the order A+B, D, C (§8 order)

```
RV connect --pin-model claude-opus-5-5 --share research --out O/01-connect
RV bench  --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --arms claude-direct-mgl,claude-tools --prompts 6 --seeds 1 --repairs 1 --tool-iterations 2 --a4 no --checkpoint O/02-ab/checkpoint.jsonl --keep-copy O/songs --out O/02-ab
RV bench  --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --arms claude-direct-mgl --prompts 6 --seeds 1,2,3,4,5,6,7,8,9,10 --repairs 0 --a4 no --checkpoint O/03-d/checkpoint.jsonl --keep-copy O/songs --out O/03-d
RV aisong --provider claude --model MODEL --share research --cap CAP1 --effort medium --timeout 600 --repo W --brief-id P001 --hints yes --seed 1 --checkpoint O/04-c-P001/checkpoint.jsonl --keep-copy O/songs --out O/04-c-P001
   (the same for P002 ... P006, one brief per process, in order)
```

`--tool-iterations 2` affects only the tools arm (B). Arm A takes `--repairs 1 --a4 no` as registered. If the
preflight cuts n, `--prompts n` and the aisong list end at Pn.

## After the paid lines (0 USD, offline)

- Arm D selection: `studio lab rank --ranker composite` over each brief's k plans (§8 arm D), before any adherence is
  computed.
- Arm R: `midigenesis_ws studio lab arm --arm A0 --prompt <text> --seed 1` per brief.
- Realisation at 5 engine seeds, as registered. In stage 1 only cost and validity are read (supplement §4).
- Run notes: the per-run C2 provenance check, the operator log (contract §8 item 10), `RV spend-total` after the run,
  and the measured cost per cell that sets stage 2's n (row 33: remaining − 1.00, capped at 30).

## Step 0 result and the arm C rule (recorded before any paid call)

- Step 0 ran from the frozen folder, 2026-12-09 16:27:56-16:27:57 EST, no-send:
  - A+B: run worst 9.351000 USD, accepted;
  - D: 60 cells, run worst 11.218800 USD, accepted;
  - C (P001): run worst 46.700890 USD, refused, above the 40.00 room.
- Recorded before the first call: **A+B n = 6 (P001-P006), D n = 6 with k = 10.**
- Arm C. The registered rule (rp031-protocol.md §7 item 2) drops it. Owner, PM session, 2026-12-09 16:29 EST, verbatim:
  "Option 2: measured cost (Recommended)". Arm C runs on measured cost (deviation row 34):
  - Stage 1 order: A+B, then D, then C on P001-P006, one process each.
  - Before each C brief, the remaining room (CAP1 minus the share's spent plus reserved) must be at least 2x the
    largest C cell cost measured so far, or 5.00 USD before the first. Otherwise C stops, and the briefs left are
    recorded as not started (room).
  - The route's request guard refuses, before sending, any request that would pass the cap. A brief stopped by the cap
    counts as failed and is never resent.
- Stage 2: n is the largest in the fixed brief order whose cost, at 2x the measured per-cell maximum of every arm
  (with C's second sample), fits the remaining balance less 1.00 USD (row 33), capped at 30.

### Arm C lines and the pre-brief check (sent to the lead, 2026-12-09)

```
RV aisong --provider claude --model claude-opus-5-5 --share research --cap 99.320934 --effort medium --timeout 600 --repo C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769 --brief-id P00n --hints yes --seed 1 --checkpoint O/04-c-P00n/checkpoint.jsonl --keep-copy O/songs --out O/04-c-P00n
```

- The lines carry no `--dry-run`, and the defaults stay: `--max-calls` 32 and `--max-tokens` 8192. A real aisong has no
  run-level worst-case refusal; the wire guard checks each request before sending (real_validation.cpp:413, 2921-2923).
- Before each brief, with nothing in flight:
  - room = 99.320934 minus the research share's committed amount from `spend-total`;
  - threshold = 2 x the largest measured C cost so far (charged USD from that brief's result.json or wire log), or
    5.00 before the first.
  - Start the brief only if room >= threshold. Log room, threshold and the decision.
- A brief cut by a refused request is failed and is never resent, and its charged cost counts in the maximum.

### Step 1 line 1 ruling (research, 2026-12-09 about 17:40 EST, before any paid call)

- The plain `connect --pin-model claude-opus-5-5 --share research --out O/01-connect` refused with rc 3,
  `keyfile.path_empty`, and sent 0 requests. At 3190b5597, connect without `--preflight` reads only `--key-file`
  (real_validation.cpp:2540-2543). The key ring is used only by the preflight and the bench/aisong chain (:1242-1243).
  No key file is created.
- Ruling: the line is skipped and is not retried. The model pin rests on four things:
  - step 0's `connect --pin-model claude-opus-5-5 --preflight yes`, which was ready and sent nothing;
  - `--model claude-opus-5-5` on every bench and aisong line;
  - the ring refusing an unknown or unpriced model before dispatch (:1238-1240);
  - check C2 on every line: the requested and served model ids equal the pin, otherwise not_run / provenance_mismatch.
- Disclosure: rp031-protocol.md §Model says the model is "selected through `connect`" from the official model list at
  run time. That live list was not read through `connect` in this window. `claude-opus-5-5` is the newest Opus in the
  official model list in force on 2026-12-09, and the served id of every call is checked against it. This is disclosed
  as a procedure difference: model, effort, timeout, arms, order and analysis are unchanged. It was decided before any
  paid call, and before any outcome existed.

### Arm C `--work` ruling (research, 2026-12-09 about 18:15 EST, before any arm C call)

- The released C line returned rc 2 at once for P001 (18:02:07 EST), with no output folder and nothing sent. Spend
  was unchanged. At 3190b5597, a real `aisong` requires `--work` (real_validation.cpp:2804, 2808), and a dry run does
  not, which is why step 0 passed.
- Ruling: add only `--work O/04-c-P00n-work` to each arm C line: a fresh, empty folder per brief, created by the route,
  beside its `--out` and kept with the outputs for custody. Nothing else changes: binary, model, effort, timeout,
  cap, brief, hints, seed, checkpoint and keep-copy. This is an operational flag the route requires, not a protocol
  change.
- The rc 2 attempt is logged in the attempt ledger as "usage refusal before dispatch, nothing sent". It is not a
  failed brief and not a C cost. P001's room decision is taken again before the retry.

```
RV aisong --provider claude --model claude-opus-5-5 --share research --cap 99.320934 --effort medium --timeout 600 --repo C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769 --brief-id P00n --hints yes --seed 1 --checkpoint O/04-c-P00n/checkpoint.jsonl --keep-copy O/songs --out O/04-c-P00n --work O/04-c-P00n-work
```

### Time correction (research, 2026-12-09)

The two ruling headings above give approximate times that are wrong. The commit times are exact:
- "Step 1 line 1 ruling" was committed at 17:34:08 EST (17a498cd8). The first A+B call came about 17:34:35.
- "Arm C `--work` ruling" was committed at 18:03:01 EST (150c29276). The run notes were updated at 18:03:27, the P001
  room check ran at 18:03:40, and the P001 retry started at 18:03:48 (file times in MidiGenesis-out).
Each ruling came before the calls it governs. The headings are left as written, since the run notes copy them
verbatim.

## Stage 2: n, cap, order and exact lines (research, 2026-12-09, after stage 1 and before any stage 2 call)

Measured per-cell maxima from stage 1 (each arm's own wire log, charged USD). Results were mapped to cells in order,
by each cell's request count. Adherence has not been computed.

| Arm | Stage 1 cells | Largest cell USD | 2x |
|---|---|---|---|
| A (claude-direct-mgl) | 6 | 0.164776 | 0.329552 |
| B (claude-tools) | 6 | 0.119724 | 0.239448 |
| D (k = 10, per brief) | 6 briefs | 0.820440 | 1.640880 |
| C (aisong, per brief) | 6 | 0.769500 | 1.539000 |
| C second sample | (as C) | 0.769500 | 1.539000 |
| Variance block (3 extra A samples per brief) | (as A) | 3 x 0.164776 | 0.988656 |

- Remaining balance: research share 500 - spent 68.556782 - reserved 0.130600 = 431.312618. Less the row 33 margin of
  1.00, that leaves 430.312618.
- Cost at n: (n - 6) x (A + B + C + D) + n x (C2 + 3A) = (n - 6) x 3.748880 + n x 2.527656 at 2x. At n = 30 this is
  89.973120 + 75.829680 = 165.802800, which is at most 430.312618. **n = 30**, the registered cap: briefs P001-P030 of
  tuning.json. Stage 2 adds P007-P030 to arms A, B, C and D, and runs the second C sample and the variance block on all
  30.
- **Cap for every stage 2 line: `--cap 499.00`.** It is compared with the share's cumulative spent, so this is the 500
  USD share less the row 33 margin. The hard stop is Sat 2026-12-12 23:59 EST.
- O2 = `C:/GIT/MidiGenesis-out/rp031/stage2`. Fixed flags on every line, as in stage 1: `--provider claude --model
  claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W`.

**Resume by checkpoint replay.** `bench` takes the first N prompts. The stage 1 answers are therefore replayed from
copies of the stage 1 checkpoints. Replay is keyed `arm|prompt|seed#n` and request-hash checked
(real_validation.cpp:721-806, 2370). It serves saved answers at 0 USD, and a mismatch is refused, never resent.
- Before block 1:
  - copy `O/02-ab/checkpoint.jsonl` to `O2/ab-checkpoint.jsonl`;
  - copy `O/03-d/checkpoint.jsonl` to `O2/d-checkpoint.jsonl`;
  - record both sha256 values.
  The stage 1 files are never written.
- After block 1, check each result.json `checkpoint` summary:
  - A+B: replayed 23, refused 0;
  - D: replayed 60, refused 0.
  - Any refusal stops stage 2 and is reported.

**Order: blocks of 6 briefs (supplement §8 Order), each block A+B, then D, then C.** Block b = 2..5 sets N = 6b
(12, 18, 24, 30):

```
RV bench --provider claude --model claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W --arms claude-direct-mgl,claude-tools --prompts N --seeds 1 --repairs 1 --tool-iterations 2 --a4 no --checkpoint O2/ab-checkpoint.jsonl --keep-copy O2/songs --out O2/b{b}-ab
RV bench --provider claude --model claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W --arms claude-direct-mgl --prompts N --seeds 1,2,3,4,5,6,7,8,9,10 --repairs 0 --a4 no --checkpoint O2/d-checkpoint.jsonl --keep-copy O2/songs --out O2/b{b}-d
RV aisong --provider claude --model claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W --brief-id P0nn --hints yes --seed 1 --checkpoint O2/c-P0nn/checkpoint.jsonl --keep-copy O2/songs --out O2/c-P0nn --work O2/c-P0nn-work
```

(aisong is run once per brief of the block, one process at a time. The analysis reads A, B and D from the N = 30
folders `O2/b5-ab` and `O2/b5-d`, and C from stage 1 P001-P006 plus `O2/c-P007`..`c-P030`.)

**Then the second C sample, P001-P030 in order.** One process each, the same seed 1 and a FRESH checkpoint, so nothing
is replayed and the LLM sample is new:

```
RV aisong --provider claude --model claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W --brief-id P0nn --hints yes --seed 1 --checkpoint O2/c2-P0nn/checkpoint.jsonl --keep-copy O2/songs --out O2/c2-P0nn --work O2/c2-P0nn-work
```

**Then the variance block.** Three extra arm A samples per brief, with a fresh checkpoint. Seeds 2-4 only label the
samples: the request text carries no seed.

```
RV bench --provider claude --model claude-opus-5-5 --share research --cap 499.00 --effort medium --timeout 600 --repo W --arms claude-direct-mgl --prompts 30 --seeds 2,3,4 --repairs 1 --a4 no --checkpoint O2/var-checkpoint.jsonl --keep-copy O2/songs --out O2/var-a
```

**Rules on every line.**
- C2 check per line, as in stage 1.
- The room rule before each C and C2 brief: room = 499.00 - spent - reserved must be at least 2x the largest C cost
  so far, with the stage 1 C costs included.
- Stop and report on any rc other than 0, any replay refusal, a provenance mismatch, or a parse failure.
- Nothing is resent.

**Offline, 0 USD:** arm D ranking (`studio lab rank --ranker composite`, which never sees attribute verdicts), arm R
(`studio lab arm --arm A0 --seed 1`) for P001-P030, and realisation at 5 engine seeds. All three run after the paid
lines, on the frozen build. The Qwen stratum needs LM Studio and is not part of this release.

### Stage 2: an arm C plan refusal is a failed brief, not a stop (research, 2026-12-09, before P012)

- C P011 (stage 2, 18:48:33-18:49:41 EST) returned rc 3. It sent 2 requests, both served by claude-opus-5-5 and both
  ok, for 0.191928 USD. The plan was refused after its one repair turn: `plan.status` "refused", `real_path` "failed",
  reasons `mgl.parse.unexpected_token (18:91)`. There was no song and no offline fallback. Replay refused 0, uncertain 0,
  without result 0. This is a model outcome under the registered route, so it is not a provenance failure.
- Ruling:
  - P011 counts as a run, failed C brief under intention to treat, at its charged cost, and is never resent.
  - The driver's stop rule is narrowed for aisong only: rc 3 is a recorded failed brief, and the run continues, only
    when ALL of the following hold: `plan.status` is "refused"; replay refused, uncertain and dispatched_without_result
    are all 0; every dispatch and result names claude-opus-5-5; and no offline fallback was used.
  - Every other rc, and any rc 3 that misses one of these conditions, still stops the run.
  - The cost of a failed brief counts in the room rule's maximum.
- Resume at P012, then blocks 3-5, C2 and the variance block, on rp031-s2b.sh with this rule added.

### Pre-analysis rulings (research, 2026-12-09, before any adherence value is computed)

These settle gaps in the registered text found while writing the report skeleton (22c03a4ec). No adherence value,
rank or realised song from any arm had been computed or opened when they were written. The registered texts are
not edited.
- **Arm B as registered** (given to the lead and PM in session messages during stage 1, recorded here): arm B runs
  with `--tool-iterations 2` exactly as registered. Stage 1's 6/6 `tool.loop_limit` is reported as a finding, and the
  cells count as failures (0) under ITT. Any change to arm B is an owner decision and has not been made.
- **Test direction.** Each registered one-sided test has the alternative that arm C's per-brief value is greater than
  the comparator's (C vs A, C vs B, C vs D). This is the direction of the plan-first hypothesis the supplement tests.
  Hodges-Lehmann shifts and bootstrap CIs are reported two-sided beside it.
- **Engine seeds.** The 5 engine seeds are 1, 2, 3, 4 and 5 for every plan in every arm.
- **Arm C cell source.** Arm C's cell is its committed MGL plan, realised offline at the same 5 engine seeds as every
  other arm, with the seed mean as the value. This keeps the realisation step identical across arms. The route's own
  final song is reported as a sensitivity row only. A refused or failed plan is 0 under ITT.
- **Hash re-check.** The index.csv re-check uses `cmake -E sha256sum` per file, because no studio or mg_evidence command
  does it on the frozen build.
- All results are exploratory (owner, 2026-12-09). The Holm family is applied as registered, not as confirmatory evidence.
- **Variance block statistic** (added 2026-12-09, about 19:15 EST, still before any adherence value): no single
  test-retest statistic is registered, so the variance block reports only per-brief range and SD of adherence over
  the four arm A samples and their medians over briefs. No ICC or test is added.
- **Undefined realised key** (added 2026-12-09, about 19:50 EST, before any adherence value): on the frozen build the
  notes-only key estimate returns its legacy C major for empty or flat pitch input (key_estimate.cpp:113-127), and
  brief_adherence.cpp:717-739 emits that key with no defined check, so a C major brief can be "met" on no evidence
  (REV-12 construct checks, rev12-construct-checks.md). The primary analysis keeps the registered E63 rule unchanged. A
  sensitivity row recounts adherence with the key verdict set to not met wherever the realised song has no notes or a
  flat pitch-class distribution (confidence 0), and the report gives the number of such cells per arm.
- **Truncated role answers** (added 2026-12-09, about 19:30 EST, during stage 2, before any adherence value):
  in arm C, a role result can come back with HTTP 200 and stop_reason max_tokens (ok=false). An example is P014, with
  one of 23 results. This is the route's own behaviour under its registered max_tokens. It is not a provenance,
  transport or replay failure, so it neither stops the run nor changes the cell; the cell's outcome is what the route
  produced. The report adds a descriptive column per arm C cell: role results with ok=false or stop_reason max_tokens.
  Their cost counts as usual.

## RC1 exploratory supplement: protocol record (2026-12-09 evening)

Owner approval, verbatim via the PM session: "Full ranked package (Recommended)". The protocol is
`docs/lab/research-review-audit/rc1-supplement-spend-plan.md` at commit 943095e2f, committed blob sha256
0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205. It is recorded here before any supplement call.
Runs use `--share research --cap S0+R0` (never above 499.00), the room and time stops in that file, no resend, no
line in a quiet window and no fullsong dry-run. The per-block dry run confirms `--effort low|high` on the frozen
binary first. Hand-over order with the engineering MIDI batches: recorded below by the lead's agreement before the
first call. All supplement results are exploratory.

### Supplement hand-over order (agreed with the lead, 2026-12-09 evening, before any supplement call)

One paid stream per machine (process lock). Order after stage 2 closes (C2 and the variance block included):
R-1, M0, R-2, M1, R-3, M2, R-4, M3, R-5, M4, R-6, M5 (R-k = research rank k of the protocol at 943095e2f; M-k =
the lead's owner-approved MIDI batches). Whichever side finishes first gives the rest of the window to the other.
Hand-over: each side writes a "lock free" line with the time in its room log when a block ends; the other side
starts only after reading it and seeing in spend-total no reserved amount for the finished line. S0 is read from
spend-total right after stage 2 closes, R0 = min(370, 499.00 - S0), and the ranks that fit are logged before R-1.
The lead runs the research lines exactly as in the protocol's section 5 table (`--share research --cap S0+R0`,
model claude-opus-5-5, checkpoints, keep-copy, outputs per block), with the stage 2 guards (provenance; replay
refused 0; uncertain and dispatched-without-result 0; rc 3 a failed brief only under the 1386e257b rule; any other
rc stops). Research checks the exact command lines before R-1 and each block's evidence after it. The 35 non-quiet
offline entries start with R-1, and each operator line names the running line. The five quiet entries run in one
hand-over gap with no paid line in flight, after research reports "research quiet". Stops: no new research bench
line after Sat Dec 12 22:00 EST and no new aisong brief after 22:30 EST; blocks that do not fit are cut from the
bottom.

Correction note (2026-12-09, appended): in the hand-over record above, "the protocol's section 5 table" means the
section 3 table of rc1-supplement-spend-plan.md at 943095e2f (section 5 is the owner question).

Order change note (2026-12-09, appended before R-1): owner direction, relayed verbatim by the PM at about 20:45 EST:
"round8 can merge into main after the experiments are done, while the midi run is happening. so focus on finishing
the epxeriments plan and completing those runs first, so we can merge ronud8 into main and start gating again".
The alternating hand-over above (R-1, M0, R-2, M1, ...) is replaced by this order:
1. Stage 2 closes; the lead re-hashes the bin-root against cddd8b152 and runs the X38 check.
2. R-1, R-2, R-3, R-4, R-5, R-6 back to back, with no MIDI line between them. The 35 non-quiet offline entries run
   beside them, each operator line naming the running line.
3. The quiet window right after R-6: the five quiet entries (E06, E29, E41, E46, E49) in one gap with no paid line,
   no MIDI, no build, no ctest, no gate and no build token, after research sends "research quiet" with a sha.
4. Then M0 and the MIDI lane (M0-M5, leftover, reserve).
Unchanged: S0 is read from spend-total right after stage 2 closes (research spent plus the whole ring's printed
reserved amount), R0 = min(370, 499.00 - S0), CAPS = S0 + R0, the ranks that fit are logged before R-1; the exact
lines, the stage 2 guards, the effort-block split, research's per-block checks, the stop times (no new research
bench line after Sat Dec 12 22:00 EST, no new aisong brief after 22:30 EST) and the cut-from-the-bottom rule. The
"lock free" hand-over line is still written at the end of each block; with no MIDI between blocks the next block
starts only after spend-total shows no reserved amount for the finished one.
"Experiments done" (research definition): stage 2, R-1 to R-6 and all 40 offline entries recorded; every evidence
block-end commit and offline record saved to MidiGenesis-out with its sha256 index and a holdout path check of 0;
an evidence spend snapshot; a custody snapshot (bin-root against cddd8b152, each evidence run folder against its
MANIFEST); and research's written verdict with a sha. Round 8 may merge into main only after that, and never inside
the quiet window. This note changes the run order only, not the protocol's arms, caps, analysis or stop rules; the
order change is proposed to the owner as a deviation row (the lead appends it with the owner's words).

Runner note (2026-12-09, appended before R-1, research ruling): stages 1 and 2 ran through rv.sh, which records no
per-invocation binary hash; binary provenance for them rests on rv.sh's fixed bin-root path and whole-bin-root
re-hashes against cddd8b152 (stage 2 start 20:11, during stage 2 21:03 with 46/46, and at stage 2 close), with stage 1
bracketed by the freeze manifest and the 20:11 check (disclosed, not a deviation). From R-1, R-1..R-6 and the offline
lines run through rv2.sh, which differs from rv.sh only by hashing the executable before each invocation, logging
binary_sha256 against the expected cddd8b152 value and refusing (exit 97, nothing run) on a mismatch; command lines
and arguments are byte-identical. Exit 97 inside a block stops that block. Each block end also re-hashes all 46
bin-root files. rv2.sh's sha256 and diff are checked by research before R-1.
