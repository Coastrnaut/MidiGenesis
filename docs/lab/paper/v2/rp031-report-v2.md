# RP-031 and the paid evidence supplement: report (filled 2026-12-12 EST)

Status: filled by research on 2026-12-12 at 15:19 EST for X06 step XC-13, from stored outputs only. The scores are in
MidiGenesis-out 211edc707, folder `rc1/round-level/xc13` (hash list sha256 66366852...). The tables come from
`docs/lab/research-review-audit/xc13_adherence.py` at f3971dde4 (tables.md sha256 1104ac37..., values.csv 3f3691d0...), with the definitions
fixed before any score was opened (rulings §182, §195, §198, §199). A second count, `xc13_recount.py`, gave the same 180 values and tests. Trace:
`docs/lab/research-review-audit/rp-031/fill-record.md` section 4; open definitions: `docs/lab/research-review-audit/xc13-tables.md`.

## 1. Framing

- The owner ruled on 2026-12-09 that the RC1 freeze runs are **exploratory**. This covers RP-031 (stage 1) and the paid
  supplement (stage 2).
- The supplement registered a confirmatory Holm family of three comparisons (`paid-supplement-draft.md` §2). This report
  applies that registered analysis exactly as registered. It reports the results as exploratory. They are not
  confirmatory evidence, they move no claim grade, and they are outside the 17-primary family.
- RP-031's own outcomes (protocol §5) are descriptive: no p values for them.
- A null result means "not distinguishable at this n". It never means equivalence.
- The paper cites this work as an exploratory pilot and supplement. It never substitutes for a missing recording.

## 2. Registered texts and pins

| Item | Value |
|---|---|
| Protocol | `docs/lab/paper/v2/rp031-protocol.md`, sha256 `f84834c571e35f10b14fccb6f9ede7e549fdb60eb8f540718ebd0c3b01ddd80c` (HEAD blob; matches the registered prefix f84834c5) |
| Supplement | `docs/lab/paper/v2/paid-supplement-draft.md`, sha256 `cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b` (HEAD blob; matches the registered prefix cbab5b65) |
| Command file | `docs/lab/paper/v2/rp031-stage1-commands.md`, at the commits in section 8 |
| Evidence build | freeze commit `3190b5597e03c27e7654af6060f7b9c455e4675c`, freeze record `3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed`, release-folder manifest `cddd8b152b4ed623070401a459b1293605e5d939` (`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, 46 files) |
| Route binary (`RV`) | frozen `mg_qt_tests.exe real_validation` from the release folder of 3190b5597 (sha256 `379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741`, 37836288 bytes, manifest cddd8b152) |
| Offline binaries (`WS`, `MG`) | frozen `midigenesis_ws.exe` and `midigenesis.exe` from the same release folder; manifest cddd8b152: `midigenesis_ws.exe` sha256 `5d935f57bd2d9e8b8a1bfbce4ee79f7b82c4966816fbfd5c1d920af3d38bef77` (16901120 bytes), `midigenesis.exe` sha256 `a2de46d189793d76f30956715f367ff80ffa0b3a2d4d42bc72ba8d99e244b2f9` (6376960 bytes) |
| Worktree (`W`) | detached worktree at 3190b5597 |
| Model | `claude-opus-5-5`, pinned (section 8, item R1) |
| Effort, timeout | `--effort medium`, `--timeout 600` (deviation item 32) |
| Briefs | P001-P030 of `docs/lab/engineering/protocol/prompts/tuning.json`; verdicts from `scripts/experiments/prompt_attributes.json` |
| Units | stage 1: P001-P006; stage 2: n = 30 (the registered cap), P001-P030 |
| Arm D | k = 10 plans per brief, recorded before any call |
| Engine seeds | 5 per plan: seeds 1, 2, 3, 4 and 5 for every plan in every arm (pre-analysis ruling 15883d90a, before any adherence value) |
| Holm family | m = 3: C vs A, C vs B, C vs D; one-sided, family alpha 0.05 |
| Caps | stage 1: research share's spent at start plus 40.00; stage 2: `--cap 499.00` (500 share less the 1.00 margin, item 33) |
| Hard stop | Sat 2026-12-12 23:59 EST |

Custody: raw outputs, wire logs, songs and run records live in the private MidiGenesis-out repository. This file keeps
only run ids, paths and sha256 values. No prompt or answer text is committed here.

## 3. Provenance and C2 summary (one row per paid command line)

Filled on 2026-12-12 for X06 step XC-07 (C2 provenance, line by line). The per-line rows are in
[../../research-review-audit/xc07-provenance.tsv](../../research-review-audit/xc07-provenance.tsv). It has 224 rows: 184
paid command lines and the 40 RC1 offline entries. Its sha256 is
`fba95e5b20455b15068d7438f1a8e47078b872d74496f27ce45d3b980f0c6357`. The file carries the columns defined below where
they apply. It also gives the argv evidence and path:lines for every row. Out paths are relative to the MidiGenesis-out
root; `docs/lab/...` paths are in this repository.

Values were read only from result.json, wire logs, attempt journals, recorded call indexes, manifests and the operator
logs. No prompt or answer text and no music outcome was read or copied, and no holdout path was opened, listed or hashed.

How each row was checked:

- **Paid lines.**
  - Every dispatch in the line's wire log requests `claude-opus-5-5`, and so does result.json.
  - Every result that names a served model names `claude-opus-5-5`.
  - The effort in result.json equals the registered effort: medium, or low or high where R-2 and R-4 name it.
  - For R-1 to R-6, `--model`, `--effort` and `--timeout 600` were read from each process's argv in
    `rc1-supp/operator-binary.log`. The frozen binary hash also matched there.
  - RP-031 stage 1 and stage 2 ran through `rv.sh`, which logs no argv. For them the timeout rests on the released
    lines (`rp031-stage1-commands.md` lines 23, 44-46, 125, 160, 179-181, 191 and 198, copied into the run notes).
    The longest wall time of the 1,878 stage 1 and stage 2 results is 67 s.
- **Offline entries.**
  - Every studio call in `recorded/index.jsonl` was checked against the attempt journal: call order 1..N, count,
    program, configuration, exit code and argv all agree. The count equals the manifest's `studio_calls`.
  - Every recorded call file matches its sha256.
  - Every program is in the frozen evidence-build record for its configuration: release only, plus core-release and
    fp-fast-probe for E01, as registered. The manifest's binary hashes equal that record.
  - The step list refers only to recorded calls, and plan.json lists only the entry.
  - The run's `mg_evidence` hash in `rc1/offline/operator-binary.log` matches `cddd8b152`.

| Block | Lines | pass | provenance_mismatch | Requests or studio calls | Notes |
|---|---|---|---|---|---|
| RP-031 stage 1 | 10 | 10 | 0 | 228 | Two lines sent nothing and are rows with 0 requests: connect (`keyfile.path_empty`) and the first C P001 try (a usage refusal). |
| Stage 2 | 63 | 63 | 0 | 1,650 | A+B and D for b2-b5, C P007-P030, C2 P001-P030, var-a. |
| R-1 | 2 | 2 | 0 | 179 | Two processes wrote into one folder: segment 1 (checked from its copy) and segment 2 (wire lines 256-359). One HTTP 400 key refusal has no served id. |
| R-2 | 3 | 3 | 0 | 112 | A-low, A-high-n6, A-high. The two dry runs sent nothing and are not rows. |
| R-3 | 30 | 30 | 0 | 676 | P010 has one HTTP 503 result with no served id. |
| R-4 | 60 | 60 | 0 | 1,124 | C-high and C-low, P001-P030. The two dry runs are not rows. |
| R-5 | 1 | 1 | 0 | 300 | D2. |
| R-6 | 15 | 15 | 0 | 331 | C4, P001-P015. |
| Offline | 40 | 40 | 0 | 105,030 | E26 made no call (recorded not_run). E56, E57, E58 and E39-r3 make only `mg_evidence` calls. Earlier attempt folders were checked too. |

- **No mismatches.** No line or entry is a provenance mismatch.
- **Nothing awaits a closing record.** No paid or offline line in this scope was still running at the early end
  (rulings §174). The last paid line here (R-6 P015) ended on 2026-12-10. The last offline run (E39-r3) ended on
  2026-12-12 at 04:56 EST.
- **Six record lines are still missing.** E06, E29, E41, E46, E49 and E39-r3 pass the provenance check, but the lead's
  record lines for them are not yet in `rc1/offline/operator.log`. Their run status belongs to XC-09.
  (Dated note, 2026-12-12: the lead added the lines for the five quiet-window entries at 13:29 EST, op.log:156-160.)

| Column | Definition |
|---|---|
| line | stage and block label, e.g. `s1/02-ab`, `s2/b3-d`, `s2/c-P014`, `s2/c2-P003`, `s2/var-a` |
| run id | MidiGenesis-out run folder name |
| out path | path relative to the MidiGenesis-out root |
| rc | exit code of the line |
| requests | requests dispatched (from the wire log) |
| requested ids | distinct requested model ids on the line |
| served ids | distinct served model ids on the line |
| C2 | `pass` when every requested and served id equals `claude-opus-5-5`; otherwise `not_run / provenance_mismatch` |
| replayed / refused | checkpoint replay summary from result.json (`replayed`, `refused`) |
| uncertain | `real.uncertain` count plus dispatched-without-result count |
| fallback | `none`, or the fallback seen (any value other than `none` is a stop) |
| result.json sha256 | sha256 of the line's result.json |
| wire log sha256 | sha256 of the redacted wire log |
| checkpoint sha256 | sha256 of the checkpoint file after the line |
| index.csv sha256 | sha256 of the run's index.csv after copy and re-check |
| out-repo commit | MidiGenesis-out commit holding the batch |

| line | run id | out path | rc | requests | requested ids | served ids | C2 | replayed / refused | uncertain | fallback | result.json sha256 | wire log sha256 | checkpoint sha256 | index.csv sha256 | out-repo commit |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| all 184 paid lines | out path | see TSV | see TSV | 4,600 in all | `claude-opus-5-5` only | `claude-opus-5-5` only | 184 pass, 0 provenance_mismatch | see TSV | see TSV | none on aisong lines | see TSV | see TSV | see TSV | XC-10 (custody) | see TSV |

Committed disclosure line for stages 1 and 2 (XC-23; text id in
[../../research-review-audit/xc23-24-checks.md](../../research-review-audit/xc23-24-checks.md)):

- **RP1** (runner provenance addendum; covers RP-031 stage 1 and stage 2): "Stages 1 and 2 recorded no per-invocation
  binary hash. Binary provenance rests on the runner's fixed bin-root path (rv.sh, sha256
  db1bc9f538e372259a40b2132ebb3d34a15fd0b379ad84ce267199d6285c3633) and on bin-root checks against manifest cddd8b152:
  the window manifest at 17:32:11 EST (equal to cddd8b152), the executable check at 20:11:17, the whole-bin-root
  re-hash at 21:03:40 (46/46) and the re-hash at stage 2 close. Stage 1's paid lines (17:32:42-18:14:51) are bracketed
  by the 17:32:11 manifest and the 20:11:17 check. The no-send records before 17:32 spent nothing."
  - *Note, 2026-12-12.* The records exist and the committed line stands. In MidiGenesis-out,
    `rp031/stage1/05-window-manifest.txt` (17:32:11 EST), `rp031/binroot-rehash-20261209T2103.txt` (written 21:03:55
    EST) and `rp031/binroot-rehash-20261209T2218.txt` (written 22:18:44 EST, after stage 2 closed at 22:18:02) each
    list 46 files. All 46 sha256 values in each equal bin-root-release-manifest.txt at cddd8b152, with no file missing
    or extra. stage2/room.log:100 logs the 20:11:17 check.

The disclosure lines for the supplement blocks are in `../experiments.md` section 6.5. Those for the MIDI lane, which is
not evidence, are in section 6.6.

## 4. Attempt-ledger summary

Every attempt is listed, including attempts that sent nothing. Filled from the stored outputs on 2026-12-12.

| Column | Definition |
|---|---|
| # | attempt number in time order |
| start EST | start time from the operator log |
| stage / block | `s0`, `s1`, `s2/b2`..`s2/b5`, `s2/c2`, `s2/var` |
| arm | A+B, D, C, C2, var-A, or `connect` |
| brief | P0nn, or the prompt range for a bench line |
| rc | exit code |
| sent | requests dispatched |
| charged USD | charged cost of the attempt |
| class | one of: `ok`; `failed brief (model outcome, ITT)`; `usage refusal, nothing sent`; `cap refusal before dispatch`; `uncertain, not resent`; `not started (room)`; `skipped by ruling` |
| ITT | whether the attempt yields a cell counted under intention to treat (yes / no) |
| ruling | ruling sha that governs the attempt, if any |

| # | start EST | stage / block | arm | brief | rc | sent | charged USD | class | ITT | ruling |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | about 17:32 | s1 | connect | none | 3 | 0 | 0 | skipped by ruling | no | 17a498cd8 |
| 2 | 17:34 | s1 | A+B | P001-P006 | 0 | 23 | 1.3343 | ok | yes | 15883d90a |
| 3 | 17:40 | s1 | D | P001-P006 | 0 | 60 | 4.1539 | ok | yes | none |
| 4 | 18:02 | s1 | C | P001 | 2 | 0 | 0 | usage refusal, nothing sent (no `--work`) | no | 150c29276 |
| 5 | 18:03 | s1 | C | P001 | 0 | 24 | 0.6366 | ok | yes | 150c29276 |
| 6 | 18:06 | s1 | C | P002 | 0 | 25 | 0.6335 | ok | yes | none |
| 7 | 18:08 | s1 | C | P003 | 0 | 25 | 0.7695 | ok | yes | none |
| 8 | 18:10 | s1 | C | P004 | 0 | 24 | 0.6000 | ok | yes | none |
| 9 | 18:11 | s1 | C | P005 | 0 | 23 | 0.5495 | ok | yes | none |
| 10 | 18:13 | s1 | C | P006 | 0 | 24 | 0.5584 | ok | yes | none |
| 11 | 18:18 | s2/b2 | A+B | P007-P012 | 0 | 24 | 1.3029 | ok | yes | 15883d90a |
| 12 | 18:23 | s2/b2 | D | P007-P012 | 0 | 60 | 3.7206 | ok | yes | none |
| 13 | 18:41 | s2/b2 | C | P007 | 0 | 24 | 0.5982 | ok | yes | none |
| 14 | 18:43 | s2/b2 | C | P008 | 0 | 24 | 0.5830 | ok | yes | none |
| 15 | 18:44 | s2/b2 | C | P009 | 0 | 25 | 0.6391 | ok | yes | none |
| 16 | 18:46 | s2/b2 | C | P010 | 0 | 25 | 0.6524 | ok | yes | none |
| 17 | 18:48 | s2/b2 | C | P011 | 3 | 2 | 0.1919 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 18 | 18:51 | s2/b2 | C | P012 | 0 | 23 | 0.5006 | ok | yes | none |
| 19 | 18:52 | s2/b3 | A+B | P013-P018 | 0 | 24 | 1.2672 | ok | yes | 15883d90a |
| 20 | 18:57 | s2/b3 | D | P013-P018 | 0 | 60 | 4.3884 | ok | yes | none |
| 21 | 19:20 | s2/b3 | C | P013 | 0 | 24 | 0.5771 | ok | yes | none |
| 22 | 19:22 | s2/b3 | C | P014 | 0 | 23 | 0.5817 | ok | yes | none |
| 23 | 19:23 | s2/b3 | C | P015 | 0 | 22 | 0.5780 | ok | yes | none |
| 24 | 19:25 | s2/b3 | C | P016 | 0 | 24 | 0.5965 | ok | yes | none |
| 25 | 19:27 | s2/b3 | C | P017 | 0 | 23 | 0.6379 | ok | yes | none |
| 26 | 19:29 | s2/b3 | C | P018 | 0 | 25 | 0.6531 | ok | yes | none |
| 27 | 19:31 | s2/b4 | A+B | P019-P024 | 0 | 23 | 1.3810 | ok | yes | 15883d90a |
| 28 | 19:36 | s2/b4 | D | P019-P024 | 0 | 60 | 4.4083 | ok | yes | none |
| 29 | 19:59 | s2/b4 | C | P019 | 0 | 23 | 0.5767 | ok | yes | none |
| 30 | 20:01 | s2/b4 | C | P020 | 0 | 23 | 0.5635 | ok | yes | none |
| 31 | 20:02 | s2/b4 | C | P021 | 0 | 24 | 0.5494 | ok | yes | none |
| 32 | 20:04 | s2/b4 | C | P022 | 0 | 24 | 0.5592 | ok | yes | none |
| 33 | 20:05 | s2/b4 | C | P023 | 0 | 24 | 0.5413 | ok | yes | none |
| 34 | 20:07 | s2/b4 | C | P024 | 0 | 25 | 0.6741 | ok | yes | none |
| 35 | 20:09 | s2/b5 | A+B | P025-P030 | 0 | 23 | 1.3174 | ok | yes | 15883d90a |
| 36 | 20:14 | s2/b5 | D | P025-P030 | 0 | 60 | 3.9221 | ok | yes | none |
| 37 | 20:34 | s2/b5 | C | P025 | 3 | 2 | 0.1451 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 38 | 20:35 | s2/b5 | C | P026 | 0 | 24 | 0.5641 | ok | yes | none |
| 39 | 20:36 | s2/b5 | C | P027 | 0 | 20 | 0.4832 | ok | yes | none |
| 40 | 20:38 | s2/b5 | C | P028 | 0 | 24 | 0.6152 | ok | yes | none |
| 41 | 20:40 | s2/b5 | C | P029 | 0 | 24 | 0.5644 | ok | yes | none |
| 42 | 20:41 | s2/b5 | C | P030 | 0 | 23 | 0.5809 | ok | yes | none |
| 43 | 20:43 | s2/c2 | C2 | P001 | 3 | 2 | 0.1358 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 44 | 20:43 | s2/c2 | C2 | P002 | 0 | 23 | 0.5489 | ok | yes | none |
| 45 | 20:45 | s2/c2 | C2 | P003 | 0 | 25 | 0.6641 | ok | yes | none |
| 46 | 20:47 | s2/c2 | C2 | P004 | 0 | 23 | 0.5072 | ok | yes | none |
| 47 | 20:49 | s2/c2 | C2 | P005 | 0 | 23 | 0.6071 | ok | yes | none |
| 48 | 20:50 | s2/c2 | C2 | P006 | 0 | 25 | 0.5978 | ok | yes | none |
| 49 | 20:52 | s2/c2 | C2 | P007 | 0 | 23 | 0.5912 | ok | yes | none |
| 50 | 20:53 | s2/c2 | C2 | P008 | 0 | 25 | 0.6154 | ok | yes | none |
| 51 | 20:55 | s2/c2 | C2 | P009 | 3 | 2 | 0.1314 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 52 | 20:55 | s2/c2 | C2 | P010 | 0 | 24 | 0.6570 | ok | yes | none |
| 53 | 20:57 | s2/c2 | C2 | P011 | 0 | 26 | 0.7023 | ok | yes | none |
| 54 | 20:59 | s2/c2 | C2 | P012 | 0 | 25 | 0.5682 | ok | yes | none |
| 55 | 21:01 | s2/c2 | C2 | P013 | 0 | 23 | 0.5671 | ok | yes | none |
| 56 | 21:03 | s2/c2 | C2 | P014 | 0 | 25 | 0.6086 | ok | yes | none |
| 57 | 21:04 | s2/c2 | C2 | P015 | 0 | 23 | 0.5766 | ok | yes | none |
| 58 | 21:06 | s2/c2 | C2 | P016 | 0 | 24 | 0.6237 | ok | yes | none |
| 59 | 21:08 | s2/c2 | C2 | P017 | 0 | 25 | 0.7247 | ok | yes | none |
| 60 | 21:10 | s2/c2 | C2 | P018 | 0 | 22 | 0.5455 | ok | yes | none |
| 61 | 21:11 | s2/c2 | C2 | P019 | 0 | 23 | 0.6116 | ok | yes | none |
| 62 | 21:13 | s2/c2 | C2 | P020 | 0 | 26 | 0.6602 | ok | yes | none |
| 63 | 21:15 | s2/c2 | C2 | P021 | 3 | 2 | 0.1782 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 64 | 21:16 | s2/c2 | C2 | P022 | 0 | 24 | 0.5466 | ok | yes | none |
| 65 | 21:17 | s2/c2 | C2 | P023 | 0 | 22 | 0.5479 | ok | yes | none |
| 66 | 21:19 | s2/c2 | C2 | P024 | 0 | 22 | 0.5802 | ok | yes | none |
| 67 | 21:20 | s2/c2 | C2 | P025 | 3 | 2 | 0.1625 | failed brief (model outcome, ITT) | yes | 1386e257b |
| 68 | 21:21 | s2/c2 | C2 | P026 | 0 | 24 | 0.5995 | ok | yes | none |
| 69 | 21:23 | s2/c2 | C2 | P027 | 0 | 23 | 0.5605 | ok | yes | none |
| 70 | 21:25 | s2/c2 | C2 | P028 | 0 | 23 | 0.5603 | ok | yes | none |
| 71 | 21:26 | s2/c2 | C2 | P029 | 0 | 25 | 0.5976 | ok | yes | none |
| 72 | 21:28 | s2/c2 | C2 | P030 | 0 | 24 | 0.5614 | ok | yes | none |
| 73 | 21:29 | s2/var | var-A | P001-P030 | 0 | 164 | 10.7867 | ok | yes | c0727899d |

Totals row: 73 attempts; 1878 requests sent; 71.08 USD charged, all billed (booked, not billed: 0.00); research share
spent 59.320934 before and 130.396822 after (`RV spend-total`). Step 0 (16:27 EST) was no-send checks and is not listed. We found no record that the mock rehearsal registered in protocol section 8 was completed: none shows a mock brief per arm, a cap stop, an uncertain request or a key change on the frozen build. Tests of the same tool source had passed for the cap stop, the missing resend and the key change before the first paid call.

## 5. Analysis steps, in order

All steps are offline and cost 0 USD. They run on the frozen binaries, outside every repository, after the last paid
line. Adherence is computed only after the whole study ends (supplement §4). No step re-runs a paid line.

**Pre-analysis rulings.** These are in `rp031-stage1-commands.md`. Each was committed before any adherence value,
rank or realised song was computed or opened. The registered texts are not edited. The commit time is exact; the
"about" times in the command file headings are approximate.
- **Plan refusal under ITT** (1386e257b, 18:50 EST). An arm C plan refused after its repair turn is a run, failed
  brief. It counts as 0 under ITT, at its charged cost, and is never resent. The run continues only when the plan
  status is "refused", replay refused, uncertain and dispatched-without-result are all 0, every dispatch and result
  names claude-opus-5-5, and no offline fallback was used. Any other rc 3 stops the run.
- **Arm B as registered** (15883d90a, 19:08 EST). Arm B keeps `--tool-iterations 2`. Its `tool.loop_limit` cells are
  failures, 0 under ITT.
- **Test direction** (15883d90a). Each one-sided test has the alternative "C greater": arm C's per-brief value is
  greater than the comparator's (C vs A, C vs B, C vs D). HL shifts and bootstrap intervals are two-sided.
- **Engine seeds** (15883d90a). Seeds 1, 2, 3, 4 and 5 for every plan in every arm.
- **Arm C cell source** (15883d90a). Arm C's cell is its committed MGL plan, realised offline at engine seeds 1-5,
  with the seed mean as the value, as for every arm. The route's own final song is a sensitivity row only (T3).
- **Hash re-check** (15883d90a). The index.csv re-check uses `cmake -E sha256sum` per file.
- **Exploratory** (15883d90a). All results are exploratory (owner, 2026-12-09). Holm is applied as registered.
- **Variance block statistic** (c0727899d, 19:13 EST). Only per-brief range and SD over the four arm A samples, and
  their medians over briefs. No ICC and no test.
- **Undefined realised key** (dd710290c, 19:25 EST). The primary analysis keeps the registered E63 rule unchanged. A
  sensitivity row recounts adherence with the key verdict set to not met wherever the realised song has no notes or a
  flat pitch-class distribution (confidence 0). The report gives the number of such cells per arm (T3b).
- **Truncated role answers** (fcb838c67, 19:28 EST). An arm C role result with HTTP 200 and stop_reason max_tokens
  (ok=false) is the route's own behaviour. It does not stop the run and does not change the cell. A descriptive
  column counts such role results per arm C cell (T7). Their cost counts as usual.

1. **Close the spend record.** `RV spend-total` once after the last line. Record share spent and reserved.
2. **Custody check.** For each run folder, re-check every file's sha256 against its index.csv.
   - Ruled (15883d90a): no `mg_evidence` or `studio` command does this check on the frozen build. Use `cmake -E sha256sum <file>` per file and
     compare with index.csv. Any mismatch stops the analysis until resolved.
3. **Provenance (C2) table.** Fill section 3 from each line's result.json and wire log. Any line that fails C2 is
   `not_run / provenance_mismatch`, and its cells are failed under ITT.
4. **Attempt ledger.** Fill section 4 from the operator log and the run notes.
5. **Cell map.** Build the cell list: brief x arm (A, B, C, D) for P001-P030, plus C2 and the variance block.
   - A, B and D come from the N = 30 folders `O2/b5-ab` and `O2/b5-d` (stage 1 replayed into them).
   - C comes from stage 1 `O/04-c-P001`..`P006` and stage 2 `O2/c-P007`..`c-P030`.
   - C2 comes from `O2/c2-P001`..`c2-P030`; the variance block from `O2/var-a` (seeds 2, 3, 4).
   - Mark every cell `ok`, `failed`, `uncertain` or `not started`.
6. **Arm D selection** (before any adherence). Per brief, write a pool.json `{"candidates": [{"file": <plan>, "seed": n}]}`
   with the k plans, compile seed = plan seed number, then:
   `WS studio lab rank --pool <pool dir> --ranker composite --json`.
   The ranker never sees attribute verdicts. Ties go to the lowest seed. No compiled plan means a failed cell.
7. **Arm R.** Per brief: `WS studio lab arm --arm A0 --prompt <text> --seed 1 --out <R dir>/P0nn.mid --json`.
   The prompt text is read from tuning.json at run time and is never committed.
8. **Validity.** Per plan:
   - parse: `WS studio mgl validate --mgl <plan.mgl> --json` (no error-severity diagnostic = parses);
   - compile and realise: `MG mgl compile <plan.mgl> --out <cell dir>/s<seed>.mid --seed <seed>` at each of the 5
     engine seeds (rc 0 and a written file = realises).
   - Record the failure code when it fails.
   - Ruled (15883d90a, before any adherence value): arm C's cell is its committed MGL plan realised at engine seeds
     1-5, as for every arm; the route's own final song is a sensitivity row only.
   - Ruled (1386e257b): an arm C plan refusal with clean provenance is a failed cell, 0 under ITT.
9. **Adherence** (E63 rule, realised notes). Per realised song:
   `WS studio lab attributes --brief scripts/experiments/prompt_attributes.json --prompt-id P0nn --score <song.mid> --mode e63 --json`.
   - No `--plan`: e63 uses the neutral plan, so verdicts come from notes, not declarations.
   - Cell value = met / non-null verdicts, averaged over the 5 engine seeds.
   - Output fields (source `src/analysis/brief_adherence.cpp` `labAttributeVerdicts`, schema `mg.lab_attributes/1`):
     `attributes[]` rows `{name, stated, realised, met}` with e63 names `key_tonic`, `mode`, `tempo`, `metre`;
     `met` is true, false or null (null = not text-stated). `share` = met / non-null `met` rows (the e63 score; null
     when none is stated). Also `all_met`, `key_met`, `tempo_pass`, `metre_pass`, `realised {key, tempo, metre}`,
     `rule` (`e63`), `prompt_id`, `inputs`. Cell value = mean of `share` over the 5 seeds.
   - ITT: a failed, uncertain or not-started cell is 0. Per-protocol: those cells are dropped, pairwise.
   - Sensitivity, ruled (dd710290c): recount `share` with the key verdict set to not met wherever the realised song
     has no notes or a flat pitch-class distribution (realised key confidence 0). Count such cells per arm. Fill T3b.
     The primary values keep the registered E63 rule.
   - Arm C truncation column, ruled (fcb838c67): per arm C and C2 cell, count role results with ok=false or
     stop_reason max_tokens, from the cell's result.json. Descriptive only; the cell value is unchanged. Fill T7.
10. **Descriptive tables.** Medians and ranges per arm (tables T1-T3, T6). Optional interval for a median:
    `WS studio stats bootstrap --params '{"method": "percentile", "statistic": "median", "units": [...]}' --json`.
11. **Registered constants.** `WS studio stats describe --json`. Record bootstrap resamples, seed and method ids.
12. **Registered comparisons** (exploratory framing). For X in A, B, D: write per-brief differences C - X (n = 30, ITT)
    to a JSON file, then:
    `WS studio stats paired --params '{"data": "<diffs C-X>.json", "test": "wilcoxon", "alternative": "greater", "hl": true, "mde_power": 0.80, "alpha": 0.05}' --json`.
    - Method `wilcoxon_signed_rank_exact`, Hodges-Lehmann shift with its bootstrap interval, achieved MDE.
    - Ruled (15883d90a): the alternative is C greater than the comparator.
    - Repeat per-protocol as a sensitivity row (same command on the per-protocol differences).
13. **Holm.** `WS studio stats adjust --params '{"correction": "holm", "p": [p_CA, p_CB, p_CD]}' --json`. ITT rows only.
14. **C2 block** (descriptive). Per brief, C2 - C on the ITT values. Median and range; share of briefs where the two
    samples differ in validity.
15. **Variance block** (descriptive). Per brief, the four arm A samples (seed 1 and seeds 2-4). Per-brief range and SD
    of adherence; median of those over briefs. Ruled (c0727899d): no single test-retest statistic is registered, so
    only range and SD are reported; no ICC or test is added.
16. **Cost for Round 7.** Per arm, cost per cell (median, range) from the wire logs. This is the RP-031 deliverable.
17. **Write-up.** Fill the tables, then record the report's sha256 in the run notes. No prompt or answer text.

## 6. Result tables

### T1. Cost per arm (descriptive, from the wire logs) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | cells | charged USD median | range | input tokens median | output tokens median | cache tokens median | calls median | repairs median | wall time s median | cells with at least one tool call (share) |
|---|---|---|---|---|---|---|---|---|---|---|
| A | 30 | 0.1209 | 0.0361 to 0.1919 | 10273.5 | 4023 | 0 / 0 | 2 | 1 | 31 | n/a |
| B | 30 | 0.0980 | 0.0505 to 0.2175 | 15569 | 1869.5 | 0 / 0 | 2 | 0 | 17 | 30 of 30 (1.000) |
| C | 30 | 0.5795 | 0.1451 to 0.7695 | 103730 | 8150.5 | 0 / 0 | 24 | 0 | 95 | 28 of 28 (1.000) |
| D (per brief, k plans) | 30 | 0.6819 | 0.3990 to 1.0862 | 44110 | 25272 | 0 / 0 | 10 | 0 | 207 | n/a |
| C2 | 30 | 0.5784 | 0.1314 to 0.7247 | 102164.5 | 8008 | 0 / 0 | 23 | 0 | 90 | 26 of 26 (1.000) |
| var-A | 90 | 0.1194 | 0.0364 to 0.2912 | 10287 | 3888.5 | 0 / 0 | 2 | 1 | 31 | n/a |
| R | 30 | 0 (design: arm R is offline and sends no request, protocol arm R "0 USD"; not a result) | n/a (design: 0 USD) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) | n/a (offline arm, sends no request) |

Columns: medians over cells; range = min-max; tokens and calls from the wire log; wall time from the first dispatch to
the last result of the cell. Tool-call column: the supplement sheet field "arm B share of cells with at least one tool
call" (offered vs used), counted from the wire log. Fill it for arm B. For another arm, fill it only if its wire log
shows tools offered; otherwise write n/a. It is a description, not a test, and changes no cell value.

### T2. Validity per arm (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | cells | parses | compiles | realises (all 5 seeds) | failed (model outcome) | uncertain | not started | top failure codes |
|---|---|---|---|---|---|---|---|---|
| A | 30 | 13 | 13 | 13 | 17 | 0 | 0 | mgl.sem.unknown_reference 14, mgl.arr.unknown_instrument 2, mgl.harm.cadence_mismatch 1 |
| B | 30 | 0 | 0 | 0 | 30 | 0 | 0 | tool.loop_limit 30 |
| C | 30 | 28 | 28 | 28 | 2 | 0 | 0 | mgl.parse.unexpected_token 1, lint.range.role_gate 1 |
| D (selected plan) | 30 | 23 | 23 | 23 | 7 | 0 | 0 | no valid plan among the 10 (7 briefs); over all 241 failed plans: mgl.parse.unexpected_token 121, mgl.sem.unknown_reference 69, mgl.arr.unknown_instrument 19 |
| C2 | 30 | 26 | 26 | 26 | 4 | 0 | 0 | mgl.parse.unexpected_token 2, mgl.arr.unknown_instrument 2 |
| var-A | 90 | 44 | 44 | 44 | 46 | 0 | 0 | mgl.sem.unknown_reference 31, mgl.arr.unknown_instrument 6, mgl.harm.cadence_mismatch 3 |
| R | 30 | n/a (no plan) | n/a (no plan) | 30 (seed 1 only) | n/a (no model) | 0 | 0 | none |

Counts out of the arm's cells. A cell realises when all 5 engine seeds give a song.

### T2b. Cells not counted as model outcomes, per arm (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | not run (funds) | not run (cap) | not run (time) | stopped mid-cell | provider-side |
|---|---|---|---|---|---|
| A | 0 | 0 | 0 | 0 | 0 |
| B | 0 | 0 | 0 | 0 | 0 |
| C | 0 | 0 | 0 | 0 | 0 |
| D (selected plan) | 0 | 0 | 0 | 0 | 0 |
| C2 | 0 | 0 | 0 | 0 | 0 |
| var-A | 0 | 0 | 0 | 0 | 0 |

Classes 3-7 of the shared class list (`docs/lab/research-review-audit/lanes/exploratory-closeouts-deviation-001.md` §1.2).
T2's "uncertain" column equals class 6 uncertain cells; its "not started" column equals classes 3, 4 and 5. Under the
registered ITT rule these cells count 0; they are not observed model failures. PP rows drop them.
T2b's "stopped mid-cell" column counts every class 6 cell; those that are not uncertain are that column minus T2's "uncertain" column. Class 6 cells that are not uncertain and all class 7 cells are in no T2 outcome column. Per arm: cells = realises + failed (model outcome) + uncertain + not started + (stopped mid-cell - uncertain) + provider-side.

### T3. Brief adherence per arm (median and range over briefs) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | ITT n | ITT median | ITT range | PP n | PP median | PP range |
|---|---|---|---|---|---|---|
| A | 30 | 0.000 | 0.000 to 1.000 | 13 | 1.000 | 0.000 to 1.000 |
| B | 30 | 0.000 | 0.000 to 0.000 | 0 | not estimable (0 cells) | not estimable (0 cells) |
| C | 30 | 1.000 | 0.000 to 1.000 | 28 | 1.000 | 0.000 to 1.000 |
| D | 30 | 1.000 | 0.000 to 1.000 | 23 | 1.000 | 0.000 to 1.000 |
| R (context) | 30 | 1.000 | 0.000 to 1.000 | 30 | 1.000 | 0.000 to 1.000 |

ITT: failed, uncertain and not-started cells count as 0. PP: only cells that realised.

| Sensitivity row | ITT n | ITT median | ITT range | PP n | PP median | PP range |
|---|---|---|---|---|---|---|
| C (route's own final song; ruling 15883d90a) | 30 | 1.000 | 0.000 to 1.000 | 28 | 1.000 | 0.000 to 1.000 |

Over all 30 briefs the median adherence was 0.000 for arm A, 0.000 for arm B, 1.000 for arm C and 1.000 for arm D, with failed cells
counted 0. Among the cells that gave a song at all five seeds it was 1.000 (13 cells), 1.000 (28) and 1.000 (23). These
groups hold different briefs, so their medians are not compared. Arm R, the offline engine with no model, had a median of 1.000 at one seed. It is context only and part of no analysis.
The final songs of arm C's route had the same median as its plans (1.000). This does not show that the edits changed nothing.

### T3c. E57 rule: adds the tempo hint and scores the key as one attribute; no test (rulings 182) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | ITT n | ITT median | ITT range | PP n | PP median | PP range |
|---|---|---|---|---|---|---|
| A | 30 | 0.000 | 0.000 to 1.000 | 13 | 1.000 | 0.500 to 1.000 |
| B | 30 | 0.000 | 0.000 to 0.000 | 0 | not estimable (0 cells) | not estimable (0 cells) |
| C | 30 | 1.000 | 0.000 to 1.000 | 28 | 1.000 | 0.500 to 1.000 |
| D | 30 | 1.000 | 0.000 to 1.000 | 23 | 1.000 | 0.100 to 1.000 |
| R (context) | 30 | 0.500 | 0.000 to 1.000 | 30 | 0.500 | 0.000 to 1.000 |

Adding the tempo hint and scoring the key as one attribute does not change the order of the
medians of arms A to D (arm R falls from 1.000 to 0.500). No test was run on this row.

### T3b. Undefined realised key (sensitivity, ruling dd710290c) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Arm | cells with no notes or flat pitch classes (confidence 0) | ITT median, key not met there | ITT range | PP median, key not met there | PP range |
|---|---|---|---|---|---|
| A | 0 | 0.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 |
| B | 0 | 0.000 | 0.000 to 0.000 | not estimable (0 cells) | not estimable (0 cells) |
| C | 0 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 |
| D | 0 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 |
| R (context) | 0 | 1.000 | 0.000 to 1.000 | 1.000 | 0.000 to 1.000 |

No scored song had an undefined key, so the recount changes nothing. Descriptive. The primary rows (T3, T4) keep the registered E63 rule.

### T4. Registered comparisons, reported as exploratory (Holm family m = 3) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Comparison | analysis set | n pairs | zero differences | HL shift | HL 95% bootstrap interval | W statistic | raw p (one-sided) | Holm-adjusted p | achieved MDE (d) |
|---|---|---|---|---|---|---|---|---|---|
| C vs A | ITT | 30 | 12 | 0.500 | 0.100 to 0.500 | 157 | 0.0003 | 0.0006 | 0.48 |
| C vs B | ITT | 30 | 4 | 1.000 | 0.600 to 1.000 | 351 | < 0.0001 | < 0.0001 | 0.48 |
| C vs D | ITT | 30 | 20 | 0.000 | 0.000 to 0.500 | 40.5 | 0.1172 | 0.1172 | 0.48 |
| C vs A | PP (sensitivity) | 11 | 10 | 0.000 | 0.000 to 0.000 | 0 | 1.0000 | — | 0.87 |
| C vs B | PP (sensitivity) | 0 | not estimable (0 pairs) | not estimable (0 pairs) | not estimable (0 pairs) | not estimable (0 pairs) | not estimable (0 pairs) | — | not estimable (0 pairs) |
| C vs D | PP (sensitivity) | 22 | 18 | 0.000 | 0.000 to 0.000 | 1.5 | 0.9375 | — | 0.57 |

Differences are C minus the other arm, per brief. Holm applies to the ITT rows only. These p values are exploratory.

**C against A (one plan, at most one repair call).** Counting every brief, adherence was higher for arm C's plans than for arm A's
(Hodges-Lehmann shift 0.500, 95% bootstrap interval 0.100 to 0.500; one-sided exact Wilcoxon W+ = 157, raw p = 0.0003, Holm-adjusted p = 0.0006, m = 3; 30 briefs, of which 12 had no difference and were dropped by the test). Arm A had no accepted plan in 17 of 30 briefs and arm C in 2. After the five engine seeds, 17 cells of arm A
and 2 of arm C count as failed. In the 11 briefs where both arms have a value, the shift was 0.000 (95% interval 0.000
to 0.000; raw p = 1.0000, a sensitivity row outside the Holm family). Where both arms have a value, arm C's shift was not above 0. The difference
over all briefs therefore comes from failed cells, not from closer following of the brief.
Post hoc and descriptive: arm C scored higher in 16 briefs, lower in 2 and the same in 12, and in all 16 arm A had no accepted plan.

**C against D (the highest ranked of ten plans, designed to match arm C's median cost).** Counting every brief, the test did not show higher adherence for arm C's plans than for the plan ranked first of
ten in arm D (Hodges-Lehmann shift 0.000, 95% bootstrap interval 0.000 to 0.500; one-sided exact Wilcoxon W+ = 40.5, raw p = 0.1172, Holm-adjusted p = 0.1172, m = 3; 30 briefs, of which 20 had no difference and were dropped by the test). This does not show that the arms are equal. For 30 briefs the detectable standardised shift was about 0.48 (80% power, one-sided alpha 0.05 before the Holm step).
That figure depends only on the number of briefs. Only 10 briefs had a difference, so the test was less sensitive than it suggests.
The measured median cost per brief was 0.579 USD for arm C and 0.682 USD for arm D, so the match is approximate. Arm C's
cost includes role comments that are not part of its plan. The six cells of arms C and C2 that stopped at the plan step cost 0.131 to 0.192 USD,
so for the plan alone arm D probably spent several times more than arm C. Arm D's plans had no repair call; arms A and C could use one.
The ranking chose among accepted plans only: 9 briefs had one such plan and 14 had two or more. Arm D had no accepted plan among ten in 7 of 30 briefs and arm C none in 2.
After the five engine seeds, 7 cells of arm D and 2 of arm C count as failed. In the 22 briefs where both arms
have a value, the shift was 0.000 (95% interval 0.000 to 0.000; raw p = 0.9375, a sensitivity row outside the Holm family).
Post hoc and descriptive: arm C scored higher in 7 briefs, lower in 3 and the same in 20. In 6 of the 7, arm D had no accepted plan. In the 3, some or all of
arm C's songs were read as the major key three semitones above the named tonic, which can be an error of the key estimate or of the plan.
The p rests on few cells: if one more arm D value were 0, the raw p would lie between 0.049 and 0.090, depending on the brief.

**C against B (tool loop, at most two tool turns).** Counting every brief, adherence was higher for arm C's plans than for arm B (Hodges-Lehmann shift 1.000, 95% bootstrap interval 0.600 to 1.000; one-sided exact Wilcoxon W+ = 351, raw p < 0.0001, Holm-adjusted p < 0.0001, m = 3; 30 briefs, of which 4 had no difference and were dropped by the test). Arm B gave no accepted plan in any of
its 30 cells, because each one stopped at the registered limit of two tool turns. Every arm B value is therefore 0, and the
result shows only that arm B failed at that limit. It is no evidence against tools in general. There is no per-protocol row, because arm B has no value (rulings §20.7).

**Limits of all three comparisons.** These results are exploratory, and the Holm correction does not make them confirmatory. In RP-031 arm C ran after arms A, B and D
in every block, and the repeat samples C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium
cells. A change at the provider over those hours cannot be told apart from a difference between arms. Arm C's value comes from the
plan its route kept, so the comparison measures arm C's planning step, not the route with several roles. Each brief has few
scored attributes: one in 7 briefs, two in 21 and three in 2. In every scored song, tonic and mode got the same verdict, because both come from one key estimate.
So in 28 of the 30 briefs the score is in effect one check, whether the song is in the named key. The estimate is only ever major or minor.
For the one mixolydian brief (P021, D mixolydian) the rule counts G major as right, because it has the same notes, and D major as wrong; every scored RP-031 song of that brief was read as D major and got 1/3. A failed cell counts 0, so a difference can come from how many
plans were accepted as well as from how well the songs follow the brief. Adherence checks the key, mode and metre that the brief names against the song.
It does not measure musical quality, and nobody listened to the songs for it.

### T4b. Pairs holding a zero that is not a model outcome (exploratory, owner 2026-12-09; not confirmatory evidence)

| Comparison | pairs with either arm in classes 3-6 | pairs with either arm in class 7 |
|---|---|---|
| C vs A | 0 | 0 |
| C vs B | 0 | 0 |
| C vs D | 0 | 0 |

These zeros are counted 0 by the registered ITT rule; they are not observed model failures. The PP rows are the only
view without them. Blocks ran A+B, D, C, then C2 and the variance block, so stops near the end of the window fall on arm
C first, which would bias the ITT comparisons C vs A, B and D against C. No such cell occurred.

### T5. C2 block (second arm C sample, descriptive) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Measure | value |
|---|---|
| briefs with both samples | 30 (25 have an accepted plan in both, recorded) |
| C2 - C adherence, median | 0.000 |
| C2 - C adherence, range | -1.000 to 1.000 |
| briefs where validity differs | 4 |

In a second sample of arm C, run after all other arms, the median change per brief was 0.000 (range -1.000 to 1.000), and 4 of 30 briefs had a
valid plan in only one of the two samples. A median change of 0 does not mean that the samples agree; the range and the 4 briefs show how much they differ.

### T6. Variance block (arm A test-retest, descriptive) (exploratory, owner 2026-12-09; not confirmatory evidence)

| Measure | value |
|---|---|
| briefs with 4 samples | 30 |
| per-brief adherence range, median over briefs | 1.000 |
| per-brief adherence SD, median over briefs | 0.500 (divisor n - 1) |
| briefs where validity differs across the 4 samples | 23 |

Over four samples of arm A, the adherence of one brief varied by a median range of 1.000 (SD 0.500). In 23 of 30 briefs some samples gave a
valid plan and others did not, and a failed sample counts 0. So the spread includes whether a plan was accepted
at all. One sample per brief is a noisy measure of an arm.

### T7. Per-brief table (exploratory, owner 2026-12-09; not confirmatory evidence)

| Brief | A | B | C | D | R | C2 | var-A (4 samples) | C truncated role answers | C2 truncated role answers | notes |
|---|---|---|---|---|---|---|---|---|---|---|
| P001 | 0.800 | 0 | 0.000 | 1.000 | 1.000 | 0 | 0.800, 1.000, 0, 0 | 2 | 0 | s1 (A, B, C, D); B: tool.loop_limit; C2: mgl.parse.unexpected_token |
| P002 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000, 0, 1.000, 0 | 1 | 6 | s1 (A, B, C, D); B: tool.loop_limit |
| P003 | 0 | 0 | 0.200 | 1.000 | 1.000 | 1.000 | 0, 0.400, 1.000, 0 | 2 | 3 | s1 (A, B, C, D); B: tool.loop_limit; A: mgl.harm.cadence_mismatch |
| P004 | 1.000 | 0 | 1.000 | 0.200 | 1.000 | 0.800 | 1.000, 0.600, 1.000, 0 | 4 | 3 | s1 (A, B, C, D); B: tool.loop_limit |
| P005 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000, 1.000, 1.000, 1.000 | 5 | 2 | s1 (A, B, C, D); B: tool.loop_limit |
| P006 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000, 0, 0, 1.000 | 3 | 5 | s1 (A, B, C, D); B: tool.loop_limit |
| P007 | 0 | 0 | 0.000 | 1.000 | 0.000 | 1.000 | 0, 0, 0, 1.000 | 3 | 4 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P008 | 1.000 | 0 | 1.000 | 1.000 | 0.000 | 1.000 | 1.000, 0, 0, 0 | 3 | 1 | B: tool.loop_limit |
| P009 | 0 | 0 | 1.000 | 1.000 | 1.000 | 0 | 0, 1.000, 1.000, 1.000 | 4 | 0 | B: tool.loop_limit; A: mgl.sem.unknown_reference; C2: mgl.arr.unknown_instrument |
| P010 | 0 | 0 | 1.000 | 1.000 | 0.000 | 1.000 | 0, 0, 1.000, 1.000 | 2 | 3 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P011 | 1.000 | 0 | 0 | 0 | 0.000 | 1.000 | 1.000, 0, 0, 1.000 | 0 | 2 | B: tool.loop_limit; C: mgl.parse.unexpected_token; D: no valid plan of 10 |
| P012 | 0 | 0 | 1.000 | 1.000 | 0.000 | 1.000 | 0, 1.000, 1.000, 0 | 4 | 3 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P013 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 0, 0, 0 | 5 | 5 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P014 | 0 | 0 | 1.000 | 0 | 0.000 | 1.000 | 0, 0, 1.000, 1.000 | 4 | 4 | B: tool.loop_limit; A: mgl.sem.unknown_reference; D: no valid plan of 10 |
| P015 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000, 1.000, 0, 0 | 6 | 4 | B: tool.loop_limit |
| P016 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 0, 1.000, 1.000 | 3 | 2 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P017 | 0 | 0 | 1.000 | 1.000 | 0.000 | 1.000 | 0, 1.000, 0, 0 | 4 | 3 | B: tool.loop_limit; A: mgl.arr.unknown_instrument |
| P018 | 1.000 | 0 | 1.000 | 0 | 0.000 | 1.000 | 1.000, 1.000, 1.000, 0 | 1 | 2 | B: tool.loop_limit; D: no valid plan of 10 |
| P019 | 0 | 0 | 1.000 | 0 | 1.000 | 1.000 | 0, 0, 0, 0 | 4 | 2 | B: tool.loop_limit; A: mgl.sem.unknown_reference; D: no valid plan of 10 |
| P020 | 1.000 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 1.000, 1.000, 1.000, 1.000 | 3 | 2 | B: tool.loop_limit |
| P021 | 0 | 0 | 0.333 | 0.333 | 0.333 | 0 | 0, 0.333, 0.333, 0 | 3 | 0 | B: tool.loop_limit; A: mgl.sem.unknown_reference; C2: mgl.arr.unknown_instrument |
| P022 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 1.000, 1.000, 0 | 3 | 4 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P023 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 0, 0, 1.000 | 2 | 3 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P024 | 0 | 0 | 1.000 | 1.000 | 0.000 | 1.000 | 0, 0, 0, 0 | 3 | 6 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P025 | 0.000 | 0 | 0 | 0.000 | 1.000 | 0 | 0.000, 0.000, 0.000, 0.200 | 0 | 0 | B: tool.loop_limit; C: lint.range.role_gate; C2: mgl.parse.unexpected_token |
| P026 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 0, 0, 0 | 2 | 2 | B: tool.loop_limit; A: mgl.arr.unknown_instrument |
| P027 | 1.000 | 0 | 1.000 | 0 | 1.000 | 1.000 | 1.000, 1.000, 0, 1.000 | 6 | 4 | B: tool.loop_limit; D: no valid plan of 10 |
| P028 | 1.000 | 0 | 1.000 | 0 | 1.000 | 1.000 | 1.000, 1.000, 0, 0 | 4 | 4 | B: tool.loop_limit; D: no valid plan of 10 |
| P029 | 0 | 0 | 1.000 | 1.000 | 1.000 | 1.000 | 0, 1.000, 0, 1.000 | 2 | 3 | B: tool.loop_limit; A: mgl.sem.unknown_reference |
| P030 | 0 | 0 | 1.000 | 0 | 0.000 | 1.000 | 0, 0, 0, 1.000 | 2 | 3 | B: tool.loop_limit; A: mgl.sem.unknown_reference; D: no valid plan of 10 |

Cells hold ITT adherence; a failed cell shows 0 and its class in notes, and a song that met no scored attribute shows 0.000. Every plan gave a song at all five seeds. The truncated columns count role results with
ok=false or stop_reason max_tokens (ruling fcb838c67). They are descriptive and change no cell value.

Two counts of truncated role answers, per arm or block. The headline is the wider one, and the T7 columns use it.

| Count | Definition | C | C2 | R-3 | R-4 low | R-4 high | R-6 |
|---|---|---|---|---|---|---|---|
| Wider (headline) | role results that stopped at max_tokens, whether the wire log marks them ok or not | 90 | 85 | 88 | 2 | 149 | 48 |
| Narrower | of those, the results the wire log marks ok=false (`response.truncated`) | 3 | 3 | 5 | 1 | 26 | 1 |

Committed disclosure line for truncated role answers (XC-23):

- **I56b** (register item 56, update of 2026-12-11; covers arms C and C2 here, and R-3, R-4 and R-6): "When a role
  answer was cut at the token limit, that role's model contribution (commentary, critique or proposal) was silently
  discarded and the role fell back to its offline behaviour; the notes, compiled from the plan, were not replaced."
  - *Note, 2026-12-12.* All of these results stopped at 400 output tokens. The wire log does not show for each one
    whether the contribution was discarded; role.cpp:422 refuses a role reply that stopped at max_tokens even when the
    result is marked ok, so the narrower count must not be read as the number of lost contributions. One R-3 result
    failed for another reason (HTTP 503) and is in neither count. R-3, R-4 and R-6 are supplement blocks, shown as
    context and never pooled with C or C2.
  - *Replaced for these lines, 2026-12-12* (rulings §186; register item 56, last update): "In 128 of the 146 songs at
    least one role answer was cut at the token limit and discarded without notice. These answers are comments and change
    no notes. All note edits after the plan come from offline rules, not from the model." The 146 songs are those of C,
    C2, R-3, R-4 and R-6 that reached the role step. All 462 answers of the wider count were discarded, so the wider
    count is the number of answers lost to the limit; the sentence above about the narrower count stands.
  - *Who wrote the notes.* The model wrote the plan and, at most, comments. All 303 note edits after the plan (133 of the
    146 songs) came from offline rules, and no edit proposed by the model was kept. Arm C is "a model-written plan with
    model comments, edited by offline rules". 116 cut answers belonged to two roles that can propose edits; their content
    is not stored.

### T8. Qwen stratum (exploratory, owner 2026-12-09; not confirmatory evidence)

Not part of this release (stage 2 ruling 50ee0f937: it needs LM Studio). The table stays empty. It would never be pooled
with Claude.

## 7. Cost per cell for Round 7 (exploratory, owner 2026-12-09; not confirmatory evidence)

Measured costs (XC-24, 2026-12-12): provider-billed USD from the `wire.jsonl` files of stages 1 and 2, summed in exact
decimals and matched to cells through the checkpoints. Every cell's sum equals its recorded cost. Median and range are
over all attempted cells. This table is the cost table; T7 above is the per-brief adherence table.

| Arm | cost per cell USD, median | range | cells |
|---|---|---|---|
| A | 0.120858 | 0.036108-0.191884 | 30 |
| B | 0.098036 | 0.050468-0.217532 | 30 |
| C | 0.579464 | 0.145104-0.769500 | 30 |
| D (per brief) | 0.681920 | 0.399020-1.086220 | 30 briefs (300 plans) |
| D (per plan) | 0.067302 | 0.034484-0.177664 | 300 |
| C2 | 0.578394 | 0.131364-0.724672 | 30 |
| var-A | 0.119384 | 0.036408-0.291212 | 90 |
| R | no paid call (0) | - | offline; context only (rulings §177) |

A cost per attempted cell and a cost per valid cell are different numbers. Both divide the same total.

| Arm (unit) | attempted | valid | failed | refused | total USD | total / attempted | total / valid |
|---|---|---|---|---|---|---|---|
| A (cell) | 30 | 13 | 17 | 0 | 3.567320 | 0.118911 | 0.274409 |
| B (cell) | 30 | 0 | 30 | 0 | 3.035612 | 0.101187 | none: 0 valid cells |
| C (song) | 30 | 28 | 2 | 0 | 16.954140 | 0.565138 | 0.605505 |
| D (plan) | 300 | 59 | 241 | 0 | 20.593260 | 0.068644 | 0.349038 |
| D (brief, 10 plans) | 30 | 23 | 7 | 0 | 20.593260 | 0.686442 | 0.895359 |
| C2 (song) | 30 | 26 | 4 | 0 | 16.138848 | 0.537962 | 0.620725 |
| var-A (cell) | 90 | 44 | 46 | 0 | 10.786708 | 0.119852 | 0.245152 |

- Valid: the cell status is ok (A, B, D, var-A), or the route kept a song (C, C2). A D brief is valid when at least one of
  its 10 plans is. Failed: the calls were paid for and gave no valid result. Refused: the provider refused the request.
  Two attempts that stopped before any send in stage 1 cost nothing and are not cells.
- Arm B: every cell ended in `tool.loop_limit` at the registered limit of 2 tool iterations. Its cost is that of an
  attempt under that limit, not of a finished plan made with tools.
- The totals of A, B, C, D, C2 and var-A add up to 71.075888 USD, which is stage 1 (9.235848) plus stage 2 (61.840040).
- These are costs only. They are descriptive, and no outcome is pooled or read as confirmatory. Method and files:
  `docs/lab/research-review-audit/xc23-24-checks.md` section 2.

## 8. Deviations and rulings

XC-11 review (research, 2026-12-12; full rows in `docs/lab/research-review-audit/xc11-deviation-review.tsv`, 144 rows):
1. Deviations are cited by deviations.md item number and append commit, never by a deviation-log row number.
2. Items 32-65 (34 items, 9 addenda to item 64), R0-R10, 6 command-file notes, BLK rulings 1-5 with the standing GO,
   its amendment and the key-switch rule, 62 run-changing research rulings and item 26's 13 open D items are listed.
3. No item was edited after its commit: each text equals its first commit; item 64 only gained appended addenda.
4. For RP-031 every ruling that changes a call predates it: R1 by 29 s (17:34:08 vs 17:34:37), R2 by 47 s, R5, R6.
5. R4 (arm B as registered, committed 19:08) changes no call; R10 (truncated answers) follows P014 but sets a column only.
6. Item 35 was appended after stage 1 (19:01); its ruling R1 predates the first call. R7-R9 await the offline analysis.
7. Items appended after their first affected call, with the governing ruling or owner words earlier: 53, 55, 60,
   64 addenda 6 and 7. Post-run disclosures that changed no call: 52, 64 addendum 3, 65.
8. Research rulings later than their first call: §32 (27 s), §94-§96 (E39-r2 under way), §155 (restart record).
9. Items 38-40 (reproduction) have no call yet; §174's lane stop times await the lead's closing record.
10. Item 26's open D items sit beside their entries' runs of record; D5, D20 and D22 cannot close in RC1 (item 42).

| # | What | Where | sha |
|---|---|---|---|
| D32 | `--timeout 600` on every paid bench and aisong line; owner-approved | deviations.md item 32 | 2cee6a447 |
| D33 | 1.00 USD margin for stage 2's n; owner-approved | deviations.md item 33 | f3ea014ef |
| D34 | arm C admitted on measured cost, not the per-cell worst case; owner-approved | deviations.md item 34 | f37e7f2a2 |
| D35 | model pinned without a live `connect` selection; owner-approved | deviations.md item 35 | 412db032c |
| R0 | step 0 result: A+B n = 6, D n = 6 with k = 10, recorded before any call; arm C on measured cost (owner 16:29 EST) | command file, step 0 | 474afb218 |
| R0b | arm C exact lines and the pre-brief room check | command file | e6a53c632 |
| R1 | step 1 line 1: plain `connect` skipped, not retried; pin via preflight, `--model`, ring refusal and C2 | command file | 17a498cd8 |
| R2 | arm C: add only `--work`, the folder the real aisong route requires; the rc 2 attempt sent nothing and is not a failed brief | command file | 150c29276 |
| R3 | exact ruling times taken from the commits | command file | 2e1657a0d |
| R4 | arm B run as registered (`--tool-iterations 2`, request bound 4); any stage 1 failures stand as model outcomes under ITT | command file, pre-analysis rulings (given in session messages during stage 1, recorded here) | 15883d90a |
| R5 | stage 2: n = 30 (registered cap), cap 499.00, block order, checkpoint replay, C2 and variance block lines | command file | 50ee0f937 |
| R6 | stage 2: an aisong plan refusal with clean provenance is a failed brief under ITT, not a stop | command file | 1386e257b |
| R7 | pre-analysis rulings: one-sided direction C greater; engine seeds 1-5; arm C cell = committed plan at the 5 seeds, route's final song as sensitivity only; hash re-check with `cmake -E sha256sum` | command file, pre-analysis rulings | 15883d90a |
| R8 | variance block reports per-brief range and SD only; no ICC or test | command file, pre-analysis rulings | c0727899d |
| R9 | undefined realised key: sensitivity row with the key verdict not met on empty or flat realised notes; primary E63 rule unchanged | command file, pre-analysis rulings | dd710290c |
| R10 | truncated arm C role answers (stop_reason max_tokens): descriptive column, no stop, cell unchanged | command file, pre-analysis rulings | fcb838c67 |

The R8-R10 headings in the command file give approximate times; the commit times above are exact.

Earlier pins: command lines b42cdd2b0, RV path and Qt check a3c34cad1, RV/W paths b26c8bcbb.

## 9. Limitations

1. **Exploratory status.** The owner ruled the RC1 runs exploratory. The registered tests are reported, but not as
   confirmatory evidence.
2. **Arm order confounding.** `bench` runs A and B in its own loop. D and C are separate commands. Blocks go A+B, D, C,
   and C2 and the variance block come last. Provider drift over the run is confounded with arm.
   The request times confirm it (rulings §190): arm C ran after arms A, B and D in every block, and the repeat samples
   C2 and var-A ran last. In R-2 and R-4 the low and high effort cells ran after the medium cells. A change at the
   provider over those hours cannot be told apart from a difference between arms. This must be repeated beside every arm
   comparison in this report. It was found before any adherence value was seen.
3. **Arm B measures the registered limit.** Observed (stage 1): arm B reached its tool-loop limit in 6 of 6 stage 1
   cells at `--tool-iterations 2` (source: `rp031-stage1-commands.md`, ruling 15883d90a). Arm B ran as registered, and
   by that ruling those cells count as 0 under ITT. So arm B measures the registered limit, not tool use in general.
4. **Arm C on measured cost.** Arm C was admitted on measured cost, not the registered worst case (D34). A brief could
   be stopped by the room rule or the cap. Such a brief counts as failed.
5. **Model pinned without a live `connect` selection** (D35). The served id of every call is checked against the pin.
6. **Development briefs.** The 30 tuning prompts were used to tune the prompt kit. Tuning on these prompts may bias
   adherence in either direction against untuned prompts.
7. **One host.** All runs used one Windows machine, one key ring and one provider window.
8. **No listener evidence.** Adherence is a rule on realised notes. It is not musical quality. No listening was done.
9. **Ties.** Adherence takes few values (84 of the 90 values from accepted plans in arms A, C, C2 and D are 0 or 1), so ties and zeros lower the power of
   the Wilcoxon test. The achieved MDE depends only on n = 30 and does not include this loss.
10. **Qwen stratum not run** in this release.
11. **Key verdict on no evidence.** On the frozen build the e63 key verdict can pass C major on empty or flat realised
    notes. The notes-only key estimate keeps its legacy C major there (key_estimate.cpp:113-127), and
    brief_adherence.cpp:717-739 emits that key with no defined check (rev12-construct-checks.md). A C major brief can
    then be "met" on no evidence. A failed cell already counts as 0 under ITT, so this affects only cells that realise.
    T3b reports the recount (ruling dd710290c).
12. **Truncated role answers.** Some arm C role answers can stop at max_tokens. The cell keeps what the route produced
    (ruling fcb838c67). T7 counts them. They are comments and change no notes.
13. **Who wrote the notes.** In arms C and C2 the model wrote the plan and, at most, comments; every note edit after the
    plan came from offline rules (rulings §186). Arm C is not evidence about several model roles writing music.

## 10. Not in this report

- No prompt or answer text, and no key material.
- No result from the sealed holdout. This study does not touch it.
- No claim grade change.
