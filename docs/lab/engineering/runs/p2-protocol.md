# P2: O extension on key 5 (protocol v1; fixed before the first send)

**Label:** "O-ext, added after O started", exploratory, not evidence. P2 is reported beside lane O and never pooled into
O's primary analysis. One labelled pooled sensitivity row with O is allowed, and it uses P2's complete pairs only. Nothing
from P2 tunes the 400 USD study.

**Approvals (verbatim, EST):**
- Owner, PM session ~13:51: "P1+P2+P3 (Rec.)". This accepted the "optimised-run extension ($60, ~50 new-brief pairs, ~4 h)".
- Owner, PM session 14:58: "7A per-lane keys (Rec.)". O, P5 and P2 use key 5.
- Owner, PM session 17:38 (relayed by the PM): "Yes, run batch 03".
- Owner, PM session 17:41 (relayed by the PM): "GO on P5, then P2 (Rec.)".
- Owner, lead session ~18:40: "Yes, P1's rule (Recommended)". This approved the funds rule below, which differs from
  protocol O's.
- **Deviation item:** 58.
- **Research rulings:** §99 (P2 = O/O-min pairs; commands, presets, fields and analysis exactly protocol O's; only the
  briefs are new), §101 (batch 03), §105, §109 (P2 standing GO once P5's ENDED mark is logged) and §114 (funds rule),
  all in research/paper `docs/lab/research-review-audit/rulings-2026-12-10.md`.

**Order on key 5:** O (ENDED 15:51:05), then P5, then P2. P2's first send comes only after P5's ENDED mark, with
S0 = P5's final S. Key 5 is released to the frozen ring only after O, P5 and P2 have ended and been reconciled (§84).

## Build, key, stream

- **Binary:** "optimised build v2 65bcd68d7", the copy used by lane O at
  `C:/GIT/MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release/mg_qt_tests.exe`, sha256
  128b46a988a372cc3d58cbd9088985dab2506da86b179fd71449cd4500ed1dfa. The driver checks it against its bin-manifest at
  the start, and checks the sha before every row.
- **Key and stream:** key 5 only, on the optimised stream and its ledger: `--share optimised --stream optimised --keys key-5`.
  - One writer at a time: no other process may be running from the O binary.
  - S is read before and after every row. P2 has its own log and its own booking line: its final S minus S0.
- **Key rule:** key 5 is P2's last key.
  - A spend refusal stops the lane with no key switch.
  - A cell refused with zero answered calls is kept, and reruns only as the same cell (attempt 2) on a later approved key.
  - A 429 is operational, never a spend refusal and never a key switch. The driver waits 60 s and redoes the same cell
    from its dry run, at most 3 times.
  - An uncertain request, or one dispatched without a result, is never resent and stops the lane.

## Line and funds rule (research §114; owner ~18:40 "Yes, P1's rule (Recommended)")

- **P2 line:** 90.00 USD (60.00 + batch 03), over S0.
- **Per row:** ROOM = S0 + 90.00 − S, and C = S + min(W, ROOM).
  - W is the row's own no-send dry run, run at `--cap S + 500` as in p5-run.sh. The binary's dry-run verdict compares
    the whole run's worst case with `--cap`, so the dry run serves only as the W probe.
  - The send carries C. The wire guard checks each real request against C before sending it.
- **Floor:** a row is sent only while ROOM ≥ 2.00. The first row below the floor and every later row are "not run (funds)".
- **Cap priority:** off. Rows run in the fixed order of p2-order.txt with no skipping.
- **Censored rows:** a cap-stopped row is censored at C and never rerun. It is reported as censored, never as an arm
  failure, and the run goes on to the next row's floor check.
- **Pairs:** a pair whose other row is not run or is censored is incomplete. Incomplete pairs are counted, but excluded
  from the within-lane O vs O-min descriptives and from the pooled sensitivity row.
- **Tail alarm:** a row charging more than 6.00 pauses the lane until research writes
  `C:/GIT/MidiGenesis-out/midi/O-ext/P2-GO-<brief>-s<seed>-<arm>`.

## Arms and commands (exactly protocol O's, §99)

The command is o-run.sh COMMON with that arm's options. Only the brief, the seed (1), the paths and the cap differ:
`aisong --provider claude --model claude-opus-5-5 --share optimised --stream optimised --keys key-5 --cap C --effort high --timeout 600 --repo C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769 --seed 1 --brief-id ID --brief TEXT --duration 180 --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536 <arm> --checkpoint <f>/checkpoint.jsonl --keep-copy O-ext/songs-<arm> --out <f> --work <f>-work`
- Arm O adds `--role-tool-turns 32`; arm O-min adds `--role-tools off`.
- O runs first on odd pairs, and O-min first on even pairs.
- `fullsong --dry-run` and `--mock` are never used as probes.

## Briefs and order

- **Briefs:** the isolated writer's P2 pool only, `C:/GIT/MidiGenesis-tmp/briefs-iso/`. Research spot-checked all three
  files (§105, §109).
- p2-batch-01.txt sha256 f896d07596affc643ffce69f4db39088ccdc902019aa68525dbe32bb08fa10c2 (25 briefs, p2-001..025)
- p2-batch-02.txt sha256 ed2b1ef9ce00375f345a2dd83f224d249b7213fcaf84a51fab89da8d4e59ab79 (25 briefs, p2-026..050)
- p2-batch-03.txt sha256 35b757fe37956052eb6bc5d163b4e04afecd2a4bfdb6de975d02ec1c857ea475 (25 briefs, p2-051..075)
- p2-order.txt sha256 f419985b6f113cf1711ecae8d91d8af2b2bf0a47bc1eca9255e29326d02d4f71 (150 rows, 75 pairs, seed 1;
  `C:/GIT/MidiGenesis-tmp/p2-order.txt`)
- **No-overlap check** (§105; the driver repeats it before the first send): it compares the case- and space-normalised
  text sha256 of the 75 P2 briefs with 375 brief texts from 25 registered and sealed lists. The lists are the MIDI lane
  batches m0..m6b, m-batch-briefs-v1 and t2-briefs-12; P1 batches 01-12; the 30 tuning prompts; and the MG-659 main and
  album fixtures. The holdout was never read. Result: **0 of 375 overlap, and there are 0 duplicates.**

## Concurrency, windows, outputs

- **Rows:** one at a time. The PAUSE markers `C:/GIT/MidiGenesis-out/PAUSE` and `O-ext/PAUSE` are checked at every row
  boundary. P2 pauses in the quiet window, and no row starts after Sat 12-12 22:30 EST.
- **Start:** p2-chain-wait.sh waits for `midi-production/P5/ENDED`, then runs
  `sh p2-run.sh 90.00 docs/lab/engineering/runs/p2-protocol.md`.
- **Outputs:** `C:/GIT/MidiGenesis-out/midi/O-ext/`.
  - index.csv columns: row, pair, arm, brief id, batch, seed, build, binary sha256, key, S, W, C, charged, minutes, rc,
    .mid path, .mid sha256, censored.
  - `P2-run.log` holds process fields only. Times come from plain `date` in EST.
  - Only paths and hashes are committed.
- **End:** "P2 ENDED" holds S0, the final S, P2's spend against its 90.00 line, and the counts of complete and incomplete
  pairs. O-ext/ENDED is touched. The reconciliation line follows, for §84's key-5 release.

## Amendments (append-only)
- (none)
