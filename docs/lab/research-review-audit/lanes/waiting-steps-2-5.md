# Waiting steps 2-5 of the shell-fix notes: prepared values, before any slot was filled

Date: 2026-12-11, about 00:15 EST. Written before any slot of any shell was filled, before T6 and before the step
deadline (Fri 2026-12-11 06:00 EST or T6, whichever comes first). Doc-only research record, new file; no existing file
is edited. Prepared by a research writer for the research lead and the filler. A step counts as done only when the
owner of the step commits it (shared rule §1.8 of `lanes/exploratory-closeouts-deviation-002.md`); this file supplies the
values, it does not by itself decide steps 3 and 4.

- Steps are numbered as in the table of `lanes/exploratory-closeouts-deviation-002.md` §1.8: 2 = R-4 field-name line,
  3 = L-3 analysis file per closeout lane, 4 = RP-210 confirm or withdraw, 5 = T1 and T2 shell header lines. Step 1 is
  done (`rp-031/fill-record-deviation-003.md`).
- Exposure statement: the writer did not open rulings-2026-12-10.md, any cells file, result.json, wire log, checkpoint,
  MidiGenesis-out, any lane log, room.log, `t1-report.md` or any run folder or output, and opened, listed or searched no
  held-out path. Inputs: the shell-fix notes named in step 1's chain, the protocols and plans cited below, and source
  code read at git HEAD and at 3190b5597 (read only). Git was used for blob bytes, last-change commit hashes and commit
  times only; no commit subject was asked for. The session's opening context showed the subjects of the five latest
  research/paper commits; none holds an RP-031, T1, T2, P1 or closeout value. Nothing was built, run or sent; no token;
  0 USD.
- Hash convention: "sha256" below is sha256 over the git blob bytes (`git cat-file blob <commit>:<path>`), the same
  convention as the notes.

## Step 2: R-4 field-name line (RP-031)

Required by `rp-031/fill-record-deviation-001.md` R-4 and `rp-031/fill-record-deviation-002.md` m-5 and m-8: one dated
line in the fill record naming, for each R-4 row, the exact field name and the frozen source file and line at 3190b5597
that writes it, before any wire log or result.json is opened.

Source checked: `tests/tools/real_validation.cpp` is byte-identical at 3190b5597 and at research/paper HEAD
(sha256 dae6b9f5c9333df3c9140f1316360c64088efadf93bf7ce8b9c825c97818f140 at both; last changed in
07c7fa0f6527c7a3587cce3639ef26ca883b4ec2), so every line number below holds at both commits.
`src/evolution/comparative_benchmark.cpp` is also unchanged between them (sha256
3d235c70efc27a953304b4fc79de3250bf46201f9c0d11260142bc34e6859bc1).

### 2a. Every field the wire log carries

The wire log is `wire.jsonl` in each command's `--out` folder (real_validation.cpp:1366, `makeWire`). Every line is one
JSON object with an `event` field. The wire guard writes it (real_validation.cpp:387-543), the checkpoint layer adds two
notice kinds (:725-807) and the key ring adds one (:372-382).

Result rows (`"event": "result"`, real_validation.cpp:494-527), one per answered or failed send:

| Field | Line | Meaning |
|---|---|---|
| `event` | 495 | always "result" |
| `id` | 496 | the send id, "<target>#<send index>@<UTC time of dispatch>"; equals the `id` of its dispatch row |
| `target` | 497 | the `--target` value of the run (default "run", :1365) |
| `ok` | 498 | true when the provider answered without a failure |
| `request_id` | 499 | the provider's request id |
| `response_model` | 500 | the model id the answer reports (the C2 provenance check reads this) |
| `stop_reason` | 501 | the provider's raw stop reason text |
| `usage_reported` | 502 | true when the answer carried usage counts |
| `input_tokens` | 503 | input tokens the provider reported for this send |
| `output_tokens` | 504 | output tokens reported for this send |
| `cache_creation_tokens` | 505 | cache write tokens reported for this send |
| `cache_read_tokens` | 506 | cache read tokens reported for this send |
| `reasoning_tokens` | 507 | reasoning tokens reported for this send |
| `tool_calls` | 508 | number of tool calls in this answer |
| `tool_names` | 512 | names of those tool calls; written only when `tool_calls` is above 0 |
| `window` | 516 | the `task` text of the first turn when that turn is JSON with a `task` string; absent otherwise |
| `wall_ms` | 517 | milliseconds from send to answer for this send |
| `charged_usd` | 518 | billed USD of this send: usage x price (:480-482); when usage is not reported and the send may have reached the provider, the send's worst case (:483-484); 0 for a send that failed before sending, and 0 for a local model |
| `failure_code` | 520 | failure code; failed sends only |
| `failure_kind` | 521 | failure kind name; failed sends only |
| `failure_message` | 522 | the failure message, redacted, at most 400 characters; failed sends only |
| `http_status` | 523 | HTTP status of the failure; failed sends only |
| `failed_before_sending` | 524 | true when the failure happened before the request left the machine; failed sends only |
| `utc` | 526 | UTC time the result row was written (ISO, milliseconds, :179) |

Dispatch rows (`"event": "dispatch"`, :455-468), one per request handed to the provider: `id` (:457), `target` (:458),
`provider` (:459, "claude" or "local"), `model` (:460, the pinned model id), `max_tokens` (:461), `input_upper_estimate`
(:462, the upper estimate of input tokens), `tools_offered` (:463, number of tools in the request), `turns` (:464),
`system_chars` (:465), `worst_usd` (:466, the request's worst case USD), `utc` (:467).

Refusal rows (`"event": "refused"`, :416-424 for the run cap, :438-446 for the combined key-ring cap), written when the
wire guard refuses before sending: `target`, `worst_usd`, `committed_usd`, `inflight_usd`, `cap_usd`, `utc`.

Checkpoint notices written into the wire log: `"event": "replay_refused"` with `key`, `reason` ("no_request_hash" or
"request_hash_mismatch"), `utc` (:745-750); `"event": "uncertain_not_resent"` with `key`, `utc` (:764-768). Key-ring
notices: `"event": "key_ring"` with `kind`, `text`, `utc` (:376-381).

The run's `result.json` repeats the totals: `wire` (`wireSummary`, :545-563, including every result row under
`results`) and `wire_log_totals` (`wireLogTotals`, :566-623, sums over all lines of the wire log, including
`dispatched_without_result`, `refused_by_cap`, `uncertain_not_resent`, `replay_refused`). These are sums of the fields
above, not new fields.

### 2b. The R-4 rows mapped to fields

| R-4 column | Field(s) | Source at 3190b5597 |
|---|---|---|
| charged USD | `charged_usd` of every result row of every attempt of the cell, summed | real_validation.cpp:518 (computed :476-487) |
| booked worst case (§4 totals row only, "booked, not billed") | `worst_usd` of the dispatch row (and of a `refused` row) | :466, :419, :441 |
| input tokens, output tokens | `input_tokens`, `output_tokens` of every result row of every attempt, summed | :503, :504 |
| cache tokens (read / write) | `cache_read_tokens` / `cache_creation_tokens`, summed the same way | :506 / :505 |
| calls | count of dispatch rows (`"event": "dispatch"`) of every attempt of the cell | :455-468 |
| record attempt's own tokens and calls (m-5) | the same four token fields and the dispatch-row count, taken from the record attempt's `--out` folder only (each attempt has its own folder and its own `wire.jsonl`, :1366) | :503-506, :455-468 |
| repairs | arms A, B, D (bench): the cell record field `repairs` in the bench's per-cell records; arm C (aisong): `plan.attempt` in result.json (planner attempt number; 1 means no repair turn) | comparative_benchmark.cpp:840 (written by real_validation.cpp:2196-2201, :2398); real_validation.cpp:2984. Not a wire-log field. Arm C reading: lead to confirm |
| wall time s | from the wire log: first dispatch `utc` (:467) to last result `utc` (:526) of the record attempt. Alternatives in the code: the bench cell record field `millis` (:2200) and aisong result.json `wall_ms` (:2943), which time the whole cell or process, not first dispatch to last result | :467, :526 |
| tool-call share | numerator: cells with at least one result row whose `tool_calls` is above 0; denominator: cells with at least one dispatch row whose `tools_offered` is above 0 | :508, :463 |
| cells that reached the model | `input_tokens` plus `output_tokens` above 0, summed over every result row of every attempt (shared rule §1.6) | :503, :504 |
| C2 provenance | `response_model` of each result row against the dispatch row's `model` | :500, :460 |

One fact the filler needs (no outcome): wire rows carry no cell id. In a bench folder (arms A, B, D: one folder holds many
cells) the cell of each send is found through the checkpoint file of the same folder, whose dispatch rows carry `key`
= "<arm>|<prompt>|<seed>#<n>" and `request_hash` (:735-739, :772-777), written in the same order as the wire dispatch
rows because cells run one after another (:2365-2413). Saved answers replayed from the checkpoint write no wire row
(:740-758). An aisong folder (arm C) holds one brief, so its wire log is one cell. The join rule is the lead's to
confirm.

### 2c. The dated line, ready to copy into the fill record

```
2026-12-11 (before any wire log or result.json is opened). R-4 fields at 3190b5597, tests/tools/real_validation.cpp (sha256 dae6b9f5c9333df3c9140f1316360c64088efadf93bf7ce8b9c825c97818f140): charged USD = wire result `charged_usd` (:518), summed over all attempts; booked = dispatch `worst_usd` (:466); input / output tokens = `input_tokens` (:503) / `output_tokens` (:504); cache read / write = `cache_read_tokens` (:506) / `cache_creation_tokens` (:505); calls = wire dispatch rows (:455-468); record attempt's own tokens and calls = the same fields in the record attempt's own wire.jsonl (:1366); repairs = bench cell `repairs` (src/evolution/comparative_benchmark.cpp:840, via real_validation.cpp:2196-2201) and aisong `plan.attempt` (:2984, lead to confirm); wall time = first dispatch `utc` (:467) to last result `utc` (:526) of the record attempt; tool-call share = result `tool_calls` (:508) over dispatch `tools_offered` (:463); reached the model = `input_tokens` + `output_tokens` above 0 (:503, :504); provenance = result `response_model` (:500).
```

## Step 3: analysis file per closeout lane (L-3)

Required by `lanes/exploratory-closeouts-deviation-001.md` L-3: each closeout section gets "Results of this lane's
registered analysis: <path> at <commit>, git-blob sha256 <value>." The research lead names the file; if none is named
before the deadline the line reads "no analysis file named before T6".

None of the lane protocols names an analysis file by path:

- `t1b-protocol.md` §8 (commit cc00354b1115d343fcc5bfa5d914774f9ab1a9da, sha256
  d63e947c6dd370d4641f4b7af51435263329e42c8294d67155620a71cf1d4b41) says "research's script, as in T1";
- `rr-replication-protocol.md` §4 (c255a3fc255e786204fb919a1437ad8e06c2b145, sha256
  262284573a3d2e335c743b432a34d7d57c9c02065fd7f619473846d16c4972bd) gives the analysis in words only;
- `surplus-options/p3-rr-more-seeds.md` (56fad1a8880bc5e857c044e45f1b2d7d1b9bfc10) says "analysis exactly as
  rr-replication-protocol.md";
- `surplus-options/p2-o-extension.md` (6a58f18c11346d2258a83cea1c4fa4c793ea1f66) says "analysis are exactly protocol
  O's";
- protocol O, `midi-frozen-vs-optimised-draft.md` §5 (fed116b43a04d617360f0ae6a931dbc56bf77093, sha256
  febea772db7773e2b74513e7fb69deaa048ae410841d01011144868ae2998ee9), gives the analysis in words only;
- P5, `docs/lab/engineering/runs/p5-protocol.md` on main (beedadd2dfe34c1e9be2505531b6f6932aa5f930, sha256
  6b5b274e0d5ef5f8d7205e2c0b69a319b78be7a8d73616f0cafc4da2b129bf8f), records cost and process fields only and names no
  analysis.

Committed analysis prep files exist for most lanes (outcome-blind, under `agents-1210b/`). They are listed as the
proposed pointers. Every row is **lead to confirm**.

| Closeout section | Proposed analysis file(s) | Commit | git-blob sha256 |
|---|---|---|---|
| 1. Frozen ring: RR-1..RR-5 | `agents-1210b/b95/rr-plan.md` (plan); `agents-1210b/b31/paired_analysis.py` (RR-1); `agents-1210b/b45/rr_samples.py` (RR arm samples) | 33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e; ca9194e931bda1fedd29d6e999de179d97757723; 8bc2ce7b4c9219d357aedda6faf67680f03ed01b | 06239836731e6225ebe3ab0dc75f98fd48a0b82198b096323c0bcf2db9128f5b; 95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3; 0bd4e3cb4d54886d04ca1bf2aa43518004a96baa49148ec08ab2309c1684a836 |
| 1. Frozen ring: T1b L1, L3-L6 | `agents-1210b/b95/t1b-plan.md` (plan); `agents-1210b/b31/paired_analysis.py` (script) | 33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e; ca9194e931bda1fedd29d6e999de179d97757723 | 3471f9552eae60756caf844e95d9973cc8b9e4e38666bae114dd9658b190ab70; 95e57cafe52f4047a60b1eb1ad93dbfabc8171d1ac091e6312b847c2bef801a3 |
| 1. Frozen ring: P3 (RR-6+) | same as RR (p3 says "exactly as" RR): `agents-1210b/b95/rr-plan.md` and `agents-1210b/b45/rr_samples.py` | as RR | as RR |
| 2. Lane O | `agents-1210b/b95/o-plan.md` | 33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e | 512e4821aaa6a1f10d0a99841c7699bf92e53815d1990294ca69e2884eaf9601 |
| 4. P5 | none exists. Proposed: `docs/lab/research-review-audit/lanes/p5-analysis.md` (new, counts and USD only, written before P5 values are opened) | to be named | to be named |
| 5. P2 | same as O (p2 says "exactly protocol O's"): `agents-1210b/b95/o-plan.md`, applied to P2 rows apart from O | 33f95d6d3b1efbdb6b2fab3f53f1c737cbc45a1e | 512e4821aaa6a1f10d0a99841c7699bf92e53815d1990294ca69e2884eaf9601 |
| 6. T1b L2 | `agents-1210b/b95/t1b-plan.md`; `agents-1210b/b31/paired_analysis.py` | as T1b above | as T1b above |

All paths above are under `docs/lab/research-review-audit/` except P5's protocol. The broader prep note
`agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md` (fc202eee400b590830570dfa1af18e7471b0c666, sha256
885d4f08d8649b606be82ac582003d8bdd41ed60f39d5b866dc8c57f849b4305) is the source the b95 plans follow; the lead may name
it instead. If the lead prefers one file per lane under `lanes/`, the proposed names are `lanes/rr-analysis.md`,
`lanes/t1b-analysis.md`, `lanes/o-analysis.md`, `lanes/p5-analysis.md` and `lanes/p2-analysis.md`, each pointing to the
files above; they must be committed before the deadline to count.

Note for the closeouts: L-3 says the closeouts carry no RR-1 estimate, no T1b verdict and no O result; the pointer line
only names where those results live.

## Step 4: RP-210 confirm or withdraw

Required by `lanes/t1-t2-analysis-plan-deviation-001.md` 210-1 as changed by `lanes/t1-t2-analysis-plan-deviation-002.md`
002-1 and `lanes/t1-t2-analysis-plan-deviation-003.md` 003-3. This is the research lead's decision; this writer makes
none (filling a ruling reference needs the rulings file, which this writer did not read).

Rules waiting (source "ruling ____" or "b4 default, no ruling" in `lanes/t1-t2-analysis-plan.md`): T1-R5 (:43), T1-R9
(:47), T1-R11 (:49), T1-R12 (:50), T2-R4 (:64), T2-R5 (:65), T2-R6 (:66), T2-R8 (:68), T2-R9 (:69), T2-R13 (:73),
T2-R14 (:74), and the §5 rows citing b4 G2, G3, G4 or G5 (:82 0-token refusal rerun, :83 all keys refused, :84 provider
refused before answering, :85 content refusal and other outcomes, :86 budget or cap code mid-cell, :88 USD).

What each confirm or withdraw must be, per the notes:

- its own dated deviation, numbered 004 onward (003 is the review fix), committed before Fri 2026-12-11 06:00 EST or T6,
  whichever comes first;
- first line in the form: "Exposure (first line, as 210-1 requires): the author had NOT read `t1-report.md`,
  rulings-2026-12-10.md, or any T1 or T2 value." (or a true statement of what was read);
- confirm: fills the ruling reference; the rule text stays word for word;
- withdraw by an unexposed author: the rule reads "not applied" and the report lists every cell, pair or block it would
  have touched; withdraw by an exposed or silent author: reported beside the rule, the rule still computed and still
  deciding the verdict.

Fallback if nothing is committed in time: each rule above stays as written and its source cell reads "b4 default, no
ruling (not confirmed before T6)".

Related, not in this step: T2-R13 also needs the lead's field map at 8555d5e46 in a dated line before any T2
result.json is opened. This file does not supply it (the reserve build's source was not read here).

## Step 5: T1 and T2 shell header lines

Required by `lanes/t1-t2-reports-deviation-001.md` T-1 and `lanes/t1-t2-reports-deviation-002.md` §1. Values read on
2026-12-11 about 00:15 EST at research/paper HEAD 4e0797f136de683b0755ebb04da6a4dfa211be2b. Each commit is the file's
last change (`git log -1 --format=%H -- <path>`); each sha256 is over the blob at that commit, which equals the blob at
HEAD. Commit times are EST.

```
- Analysis plan: `lanes/t1-t2-analysis-plan.md`, commit c3705573451c6c128b8b852c89e7c59dea986983, sha256 75715233d34f50b01175c146778bb9ca49fec62400c40a8fb755ca43e96eed37.
- Deviation 001: `lanes/t1-t2-analysis-plan-deviation-001.md`, commit 848405f375e3fdf1f10bf178e8fde1785146d199, sha256 a0b3514750753e49f898b5a2b4f3dd5f72838a73a13e232e2551671642002adf.
- Deviation 002: `lanes/t1-t2-analysis-plan-deviation-002.md`, commit 13aa297263dc9270def8062b91019e53dface272, sha256 840974e1eaa7c91d2a765bd478b1f6139134c492d4e55125ea98c3f9ae5b89f0 (git blob at that commit).
- Deviation 003: `lanes/t1-t2-analysis-plan-deviation-003.md`, commit 876b904e31213b8c30edf0b8195b663f3a80037a, sha256 073a41a13f4a33c6da4e14a2364ec686bc689991ad78e9c3e31ec786edad5a39 (git blob at that commit).
- Later deviations (004 onward, each with its first-line exposure answer): none at the time of writing (to be updated by step 4).
- Report-shell note: `lanes/t1-t2-reports-deviation-001.md`, commit 13aa297263dc9270def8062b91019e53dface272, sha256 af7754e8364f5d9f62a988694da1d00ec72668e84278bd857fbb903641b877d8.
- Report-shell note 002: `lanes/t1-t2-reports-deviation-002.md`, commit 876b904e31213b8c30edf0b8195b663f3a80037a, sha256 de8807166c2925149d3f16bcab36a60ac2aadac6feffd8bd85b17ab00ab379da.
- Shared rules: `lanes/exploratory-closeouts-deviation-001.md`, commit 13aa297263dc9270def8062b91019e53dface272, sha256 009227f4e1b5e9f42bb2f8f26275bd5d5e924bf7616d833ef4e7e5d75d8b1c3a.
- Shared rules note 002: `lanes/exploratory-closeouts-deviation-002.md`, commit 876b904e31213b8c30edf0b8195b663f3a80037a, sha256 3b188e0a7c15de33266872e90d843ab854d9e0a350efae76e65fb06a9a45dfeb.
```

Commit times (EST): c37055734 2026-12-10 19:07; 848405f37 20:54; 13aa29726 22:32; 876b904e3 22:40.

Checks against the notes: the deviation 002 and shared-rules values equal the LF hashes quoted in
`lanes/t1-t2-reports-deviation-001.md` T-1 (840974e1... and 009227f4...), so no difference needs recording. The shell
itself, `lanes/t1-t2-reports.md`, is still at commit c3705573451c6c128b8b852c89e7c59dea986983, sha256
301b1c86879b88b117234f656ab8c713fa3e3998eb4032176ce5b5c6bd17f138, as pinned in the notes (the working-tree copy hashes
differently only because of line endings on checkout).

Two more governing texts, not in the header template, offered for RT-3 (lead to confirm whether to add them as lines):
`lanes/exploratory-closeouts-deviation-003.md` (commit 4e3dfd1b445760b5fea7e36e28bf11219baf8493, 2026-12-10 22:43 EST,
sha256 4e30c830cf99fed80f16cf9cecf9016c51fe68ee289c31d430a817702f2a00f6), which amends the shared rules (n-1..n-4,
including the step 5 fallback), and its source `lanes/check-shell-fixes-002.md` (same commit, sha256
9f9e1b0d8fa883678ac504f9020732f133fa2ebb9548be9dee4566cc04c9eece).

Fallback if the header is not filled in time (deviation 003 n-2): each named text's last commit at or before the
deadline, recorded by commit hash and blob sha256; the values above are those, unless a text changes before 06:00 EST.
