# Running an experiment lane on the Claude Code CLI backend

This page is for the person who runs or writes a lane driver. It says when a lane may use the Claude Code command line
(`claude -p`) instead of the paid API, which checks run, which commands to type and what the records mean. Specs:
MG-1220 (switch and guard), MG-1221 (cell fields), MG-1222 (never pooled), MG-1223 (repo check), MG-1224 (this page),
MG-3467 (the preflight and `--backend cli` lines). A docs check (`docs.cli_runbook`) fails if a command below stops
matching the tools' help (`mg_real_run --help` included).

## The owner's rules

Owner rulings relayed by the PM on 2026-12-11 at 17:40 EST ("yea approved as recommended"), and the CLAUDE.md
offline-default amendment of the same day:

- **Q2** Only a lane started with an explicit CLI backend, or switched by the announced step below, uses the CLI. Each
  cell records the host and the auth mode. The studio's in-app path never uses the CLI.
- **Q3** A CLI lane stops when weekly usage has risen 5 points since the CLI part started, or reaches 85%. Each cell
  also has a turn cap and a time cap.
- **Q4** A lane switches to the CLI only when its protocol names the switch in advance. The switch is announced and
  logged, and the refused cell reruns as attempt 2 of the same cell. A 429 rate limit never switches anything.
- **Q5** CLI cells are a separate arm. They are never pooled with API cells. Each cell records the CLI version.
- **Q6** Nothing reads, copies or logs Claude Code's stored credentials.
- **Q7** Transcripts stay in the run folder under `out/` and are never committed; their hashes are recorded.
- **Q8** Each cell records the isolation flags it ran with.
- **Auth**: `--bare` is never passed (it forces API-key sign-in). A CLI cell is refused before it starts when any
  API-key variable such as `ANTHROPIC_API_KEY` is set; only the variable's name is checked, never its value.

## Before a lane starts

1. The lane protocol is written and hashed. If the lane may switch to the CLI, the protocol holds the line
   `backend_switch: cli` (every lane) or `backend_switch: cli lanes=P1,P5` (named lanes).
2. The driver writes `protocol_sha256 <hash>` into the lane log before the first cell.
3. The auth preflight (MG-1209) runs first in every `--backend cli` command, before Claude Code is started. It refuses
   when an API-key variable is set (writing `cli-preflight-refused.json` in the output folder) and logs the auth mode.
4. For an API lane on the key ring, the no-send probe checks the share, the caps and the key to be used, and stops
   before any request. It reads the real key, so it needs the lane's approval record (MG-5239):

```text
mg_real_run aisong --preflight yes --provider claude --share research --authorization AUTH.json --out PREFLIGHT_DIR
```

5. A CLI lane runs its cells with `--backend cli` (MG-1215; `fullsong` takes the same options). The usage file holds the
   weekly usage percent the lane reads; the start value is the reading when the CLI part began:

```text
mg_real_run aisong --backend cli --provider claude --cli-program CLAUDE_EXE --cli-version VERSION \
  --usage-file USAGE.txt --usage-start 40 --authorization AUTH.json --out RUN_DIR
```

## When the last key refuses to pay

The driver stops at the first spend refusal and logs
`spend_refusal cell=<id> attempt=1 key_label=<label> last_key=yes`. If the protocol names the switch, run:

```text
mg_evidence lane-switch announce --lane T1 --protocol PROTOCOL.md --lane-log LANE.log --cell CELL.json --attempt1-log ATTEMPT1.log --run-dir RUN_DIR
```

It writes `RUN_DIR/cells/<cell>/attempt-2.json` (same row, brief, seed, settings and order; attempt 2; backend cli;
the attempt-1 log's path and hash; `rerun_args` for the driver), the marker `RUN_DIR/backend-switched.txt`, and one
`backend_switch ...` line in the lane log. The attempt-1 log is never changed. It refuses, writing nothing, when the
protocol does not name the switch (`not_named`), the protocol hash was logged after the refusal (`not_in_advance`), the
refusal was not on the last key (`no_last_key_refusal`), the cell last stopped on a rate limit (`rate_limit`), the cell
already ran on the CLI (`already_cli`), the lane already switched (`already_switched`) or the attempt-1 log is missing.

## Before every CLI cell

Read the weekly usage at the start of the CLI part and now, then run:

```text
mg_evidence lane-switch guard --lane T1 --run-dir RUN_DIR --lane-log LANE.log --weekly-start 40 --weekly-now 43
```

It passes only for a lane started with `--started-backend cli` or with the switch marker, and only below the Q3 stop.
It logs both readings. `weekly_limit` means stop the lane now.

## After the lane: the records

Check that every cell record carries its backend fields:

```text
mg_evidence backend-fields --in CELLS.jsonl --out FIELDS.json
```

Every cell names `backend` (`api` or `cli`), `mock`, `requested_model`, `loop_turn_budget` (1 to 32 turns) and
`turns_counted_by`. A CLI cell also names `cli_version`, `cli_binary_sha256`, `host`, `auth_mode` (`subscription`),
`isolation_flags`, `cost_basis` (`estimate_subscription`), `transcript_sha256` and `cannot_match`. The `cannot_match`
list always holds at least these four: sampling is not controlled, the CLI wraps the system prompt, tools run over MCP,
and a rerun is not reproducible.

Check that the analysis never pools the two backends:

```text
mg_evidence backend-check --cells CELLS.jsonl --analysis UNITS.json --out CHECK.json
```

`pooled` means one analysis unit mixes API and CLI cells; `arm_shared` means one arm name covers both backends. Both
fail the analysis.

## A damaged spend file of another share

A paid run stops at its start with `budget.share_unreadable` and names a file, for example `r6-share-engineering.jsonl`. That file belongs to
another share of the same key list. It can't be counted, so nobody knows how much of the common limit is left. Nothing was sent, and no share of
this key list can start until the file is in order:

1. Wait until no paid run is active.
2. Copy the file, and the file with the same name and `.journal` behind it, to another folder. Never delete the whole file: its amounts would then
   count as 0.
3. When the text says "can't be read": see whether another program holds the file, or a folder stands in its place, and put that right.
4. When the text says "holds a damaged line (line 3)": open the file in a text editor and delete that line only. The program couldn't read it, so it
   didn't count.
5. Let the next paid run be one of that share. At its start it compares the file with its journal. If the damaged line held an amount, the run stops
   with `budget.records_disagree`, names the request and shows the command that books the higher amount in both files.
6. Without a `.journal` file nothing can be compared. Then look up the request on the service's usage page before anything is started.

## A damaged line about a missing amount

A paid run stops at its start with `real.key_amount_missing` and names a damaged line of its own spend file. An early version noted there, in a line of its own, what an answer had cost above the amount reserved on its
key. If this line was such a note, the key's limit counts too little. No key was read and nothing was sent:

1. Copy the spend file, and the file with the same name and `.journal` behind it, to another folder.
2. Open the spend file in a text editor and look at the named line. If you can see that it was about something else, delete that line only.
3. Otherwise replace it by the line below. Take the name of the key that the run used, and as the amount `charged_usd` from the last line above it that has this field. That is a little too much, never too little:

   ```text
   {"event":"key_missing","id":"repaired-1","key":"k1","missing_usd":0.020612}
   ```

   Use a new number for each line that you repair in this file: `repaired-2`, `repaired-3`. Of two lines with the same id only the higher amount
   counts.

4. Start the run again. It books the amount on the key and says so.

## Closed lane O: do not start its scripts

`docs/lab/engineering/runs/o-wrap.sh` and `o-run.sh` belong to lane O, which ended on 2026-12-12. They are kept byte for byte,
because the lane's records name their hashes, so they carry no warning of their own. `o-run.sh` started paid runs. Do not run or
copy either of them.

## Keeping the code honest

The repository check fails when CLI backend code passes `--bare`, reads or copies an API-key variable, or opens Claude
Code's credential file:

```text
mg_repo_check cli-auth
mg_repo_check cli-auth --self-test
```

A reviewed exception is marked on its line with `cli-auth: allow <reason>`.
