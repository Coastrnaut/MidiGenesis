# Desktop-app operator walkthrough

MG-814 (R6-197). How the research lead runs an experiment as a recorded operator session from the Claude desktop app.
Each step gives the desktop-app form first and the terminal form beside it. The rules behind the steps are in the
operator guide (operator-contract.md); the client is described in studio-client.md and replay in replay.md.

Basis: complete, runnable procedures (Pineau et al. 2021, arXiv:2003.12206).

## Before you start

- Nothing is installed for this walkthrough. No `.claude/` settings file, hook or permission flag is changed; the
  app's ordinary permission prompts apply (owner decision 2026-12-03, no safety guard). Engineering sessions in other
  worktrees are not affected.
- Offline only: the providers are `offline`, `mock`, `mock:<script>` or `replay:<transcript>`. There is no outbound
  connection and the cost is 0 USD. A mock run checks the pipeline; it is never model evidence.
- You need a built `midigenesis_ws` (its folder is `<bin>` below, for example `build/windows-msvc/Release`).
- Commands run from the root of the research worktree.

## Steps

### Step 1 - Open the research worktree

- Desktop app: open the research worktree (for example `.claude/worktrees/research-paper`) as a Code-tab session.
- Terminal: change to that folder and start `claude` there.

```sh
cd <worktree>
claude
```

### Step 2 - Scaffold a new experiment

- Desktop app: type `/r6-new-experiment <name>` in the session.
- Terminal: run the scaffold command.

```sh
python -I scripts/experiments/studio.py op new-experiment <name>
```

It writes docs/lab/experiments/<name>/ with prereg.md, run.py, fixtures.json and results/. A bad or existing name is
refused and nothing is written.

### Step 3 - Edit the experiment

- Desktop app: ask the session to fill every field of prereg.md, list the fixtures in fixtures.json and write run.py
  with the studio client, following `/r6-new-experiment`.
- Terminal: edit the three files in your editor; the steps are in .claude/skills/r6-new-experiment/SKILL.md.

The cost class must be `offline`. Pin `clock` and `seed` in every client call.

### Step 4 - Freeze it

- Desktop app: ask the session to freeze the experiment (`/r6-new-experiment` step 5).
- Terminal: run the freeze command.

```sh
python -I scripts/experiments/studio.py op freeze <name>
```

Freeze refuses an empty field, a non-offline cost class or a changed fixture (exit 7). It writes prereg.lock.json with
the lint findings. Do not edit prereg.md, run.py or fixtures.json afterwards; a change is a new experiment.

### Step 5 - Run your experiment

- Desktop app: ask the session to run the frozen experiment with the runner.
- Terminal: run the runner on the frozen entry.

```sh
python -I scripts/experiments/run_experiment.py --entry docs/lab/experiments/<name>/prereg.md --bin <bin>
```

The runner refuses a file changed after freeze (`freeze_mismatch`, `fixture_mismatch`) and writes results/run.json.

### Step 6 - Verify and replay your experiment

- Desktop app: type `/r6-replay-verify exp-<name>`.
- Terminal: verify the chain, then replay it agent-free.

```sh
python -I scripts/experiments/studio.py op verify --session exp-<name> --chain --schema
python -I scripts/experiments/studio.py op replay --session exp-<name>
```

### Step 7 - Plan a registered entry

- Desktop app: type `/r6-plan-experiment <entry>` (for example `/r6-plan-experiment E01`).
- Terminal: show the dry-run plan of the entry.

```sh
python -I scripts/experiments/studio.py op plan <entry> --session <session> --dev-bin <bin>
python -I scripts/experiments/studio.py op status --session <session>
```

### Step 8 - Run the registered entry

- Desktop app: type `/r6-run-experiment <entry>`; it follows the family runbook and stops on the stop rules.
- Terminal: run the planned session.

```sh
python -I scripts/experiments/studio.py op run --session <session>
```

### Step 9 - Verify and replay the run

- Desktop app: type `/r6-replay-verify <session>`.
- Terminal: verify the chain, then replay it agent-free.

```sh
python -I scripts/experiments/studio.py op verify --session <session> --chain --schema
python -I scripts/experiments/studio.py op replay --session <session>
```

### Step 10 - Report

- Desktop app: ask the session for the report; it gives the recorded hashes and outcomes only.
- Terminal: print the report.

```sh
python -I scripts/experiments/studio.py op report --session <session>
```

Report the values as printed. Do not round them, re-label them or call a negative outcome positive.

## Where things land

- Transcript: out/r6-operator/<session>/transcript.jsonl (hash-chained), with plan.json, catalog.json and
  replay-report.json beside it. Your own experiment records into the session `exp-<name>`.
- Lock: docs/lab/experiments/<name>/prereg.lock.json (sha256 of prereg.md, run.py, fixtures.json and the lint
  findings).
- Results: docs/lab/experiments/<name>/results/ (run.json and what run.py writes). Commit the experiment folder, never
  out/.

## Reading a replay mismatch

`op replay` prints outcome `replay_mismatch` and `first_mismatch`: the record number and the field that differed (for
example the envelope sha256 of a studio call). Open replay-report.json in the session folder for the recorded and the
replayed value. A mismatch means the run is not reproducible as recorded: stop, report the record and the hashes, and
do not rerun with changed arguments. A refusal before replay (`op.replay.unverified`, `op.replay.build_mismatch`) means
the chain does not verify or the build differs; report it as it is.

## Reading a freeze lint finding

prereg.lock.json lists each finding with its rule and line: `unseeded-random`, `wall-clock`, `unlisted-read`,
`subprocess-or-socket` or `hash-order`. A finding does not refuse the freeze, but it names a reason the run may not
replay identically. Fix it by making a new experiment, or name it in the write-up.

## When a result can be cited

Only when all of these hold: the transcript chain verifies, the experiment was frozen before the run, the agent-free
replay is identical (`replayed`), and the result equals the agent-free pipeline result. The pipeline stays the source
of record.
