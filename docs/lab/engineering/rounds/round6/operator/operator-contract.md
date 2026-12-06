# Operator guide for research sessions

MG-693 (R6-181). A short procedure for a research Claude Code session whose results should count as evidence. It is
written for the session opened on the research worktree in the Claude desktop app (Code tab), or a terminal `claude`
session started in the same folder. Neither needs a command-line flag, a hook or any `.claude/` settings change.

No safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing profile
is installed, and the session works under the desktop app's ordinary permission prompts. This guide is advice and a
checklist, not a policy: nothing reads it at run time. What makes a result citable is checked afterwards, on the
outcome, by the agent-free pipeline (section 6).

Basis: complete, runnable procedures (Pineau et al. 2021, arXiv:2003.12206) and a record of every step (Sandve et al.
2013, doi:10.1371/journal.pcbi.1003285).

Step by step from the desktop app, with the terminal form beside each step: desktop-app.md (MG-814).

Several commands below are delivered by later Round 6 features and do not exist yet. They are named as the plan states
and marked `planned: MG-NNN` in the table at the end; `docs.r6_operator_guide_commands` fails once one of them lands
and is still marked planned, so this page is updated with it.

## 1. Offline providers only

- Use only the scripted mock provider (R6-032) and the replay provider: `--provider mock:<script>` or
  `--provider replay:<audit.json>`, chosen with `studio provider select`. Both are labelled `mock` or `replay`, cost
  0 USD and are never reported as model results.
- Do not record consent, raise a budget or open a non-loopback connection. The client and the wrapper offer no verb
  for any of these. A trail is cited only when every recorded provider call used a mock or replay arm.
- A paid or live-local operator run is an optional extension, not part of this procedure, and needs a new owner cap.

## 2. Where work goes

- Write experiment scripts, MGL test songs, preregistration drafts and results write-ups under docs/lab/** of your own
  worktree. Commit those files on your own branch with ordinary git.
- Run studio write commands only against the scratch copy of the fixture project the plan names
  (`--project out/r6-operator/<session>/proj`), never against the repository's fixtures, so replay can recreate the
  state.
- Leave product code, tests and frozen Round 6 entries to the engineering session. Product-side results under
  docs/lab/engineering/rounds/round6/results/ are committed by the engineering lead after replay and pipeline
  comparison.

## 3. Record every call through the client

- Reach the studio from scripts through scripts/experiments/studio.py, or from the command line through
  `python -I scripts/experiments/studio.py op`. Every call made that way is appended to the hash-chained transcript
  out/r6-operator/<session>/transcript.jsonl.
- Calling a binary directly is allowed but is not recorded, and a result that depends on it does not count as
  operator evidence.

## 4. Scaffold and freeze before the first run

1. Scaffold with op.py new-experiment (skill `r6-new-experiment`). It writes docs/lab/experiments/<name>/ with
   prereg.md, run.py, fixtures.json and results/.
2. Fill all 23 fields of the entry form of docs/lab/round6/experiments-r6.md in prereg.md. The cost class is offline.
3. Freeze with op.py freeze before the first run. Read the lint findings it records in prereg.lock.json.
4. Never edit a frozen entry. A change is a new entry with a new name.

## 5. Show the plan, then run

1. Show the dry-run plan with op.py plan (skill `r6-plan-experiment`): the command list of
   scripts/experiments/run_experiment.py in dry-run mode, with the expected exit codes per step.
2. Run with op.py run only after the plan has been shown (skill `r6-run-experiment`).

## 6. Verify, replay and report

1. Verify the transcript chain with op.py verify --chain.
2. Replay it agent-free with op.py replay (R6-185, skill `r6-replay-verify`). Studio script steps are also checked
   line by line with `studio replay`.
3. Report the hashes and outcomes exactly as the runner wrote them (op.py report). Do not round, re-label or
   summarise a negative outcome as a positive one.

A result can be cited only when all four hold: the transcript chain verifies, the entry was frozen before the run, the
agent-free replay is identical, and the result equals the agent-free pipeline result. The pipeline stays the source of
record.

## 7. Stop rule

- Stop and report on any exit code outside the plan's expected set, any `step_unexpected_exit`, `chain_broken` or
  `replay_mismatch` outcome, or any replay mismatch.
- Never retry with changed arguments and never resend an uncertain request. Report what happened, with the step and
  the hashes, and wait.
- Read-only checks on known fixtures, such as `studio info` on the scratch project, may be repeated.

## Commands this guide names

| Kind | Name | Status | Source |
|---|---|---|---|
| op.py verb | new-experiment | exists | op-cli.md (MG-752) |
| op.py verb | freeze | exists | op-cli.md (MG-752) |
| op.py verb | plan | exists | op-cli.md |
| op.py verb | run | exists | op-cli.md |
| op.py verb | verify | exists | op-cli.md (`--chain` from MG-737) |
| op.py verb | replay | exists | op-cli.md (agent-free replay MG-740) |
| op.py verb | report | exists | op-cli.md |
| studio command | info | exists | R6-062 catalog |
| studio command | provider select | exists | R6-062 catalog |
| studio command | replay | exists | R6-062 catalog |
| skill | r6-new-experiment | exists | .claude/skills/ (MG-752) |
| skill | r6-plan-experiment | exists | .claude/skills/ (MG-810) |
| skill | r6-run-experiment | exists | .claude/skills/ (MG-810) |
| skill | r6-replay-verify | exists | .claude/skills/ (MG-810) |
| file | scripts/experiments/studio.py | exists | repository |
| file | scripts/experiments/run_experiment.py | exists | repository |
