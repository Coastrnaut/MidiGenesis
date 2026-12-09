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

## 8. Runs of record (MG-769 amendment 001)

These steps apply to every registered run on the MG-769 evidence build. They come from the FZ-02 safeguards in
specs/769-mg-769-evidence-build-freeze/amendments/001.md. The runner refuses the code-enforced ones on its own
(`wrong_build`, `dirty_tree`). The operator records the others in the run's notes.

1. Run each run of record from its own detached worktree at the freeze SHA. Never merge, build or edit there.
2. Before and after each run, in that worktree:
   - `git status --porcelain --untracked-files=all --ignored -- <class paths>` prints nothing. Ignored files count:
     a `__pycache__` is a leftover, never skipped. Before the run, the runner itself refuses `dirty_tree` on any line
     under scripts/ or tests/fixtures/;
   - no bytecode cache: mg_evidence sets PYTHONDONTWRITEBYTECODE=1 for every Python child, in every mode. This applies
     to every run of record and every dev rehearsal. The run manifest records it as
     `run_environment.env_PYTHONDONTWRITEBYTECODE`. Never pass -B instead;
   - `git diff --quiet <freeze SHA> -- <class paths>` passes;
   - note core.autocrlf and the .gitattributes hash (the run manifest's run_environment block records both);
   - hash the machine-consumed docs as on-disk bytes, and compare them with the hashes taken at the freeze.
3. Give `--bin-root` exactly as the evidence-build record's bin_root, and unset MG_EVIDENCE (or set it to the frozen
   binary). A registered run takes only `<bin-root>/release/mg_evidence` and the mg_evidence_poll beside it. Any
   other mg_evidence (a dev tree, `--dev-bin`, `--evidence-bin` or MG_EVIDENCE naming other bytes) is refused before
   anything runs.
4. Before E13 and E56..E58, verify the X38 regenerated corpus against its MANIFEST.sha256, and stop on a mismatch.
   Before each run, check the .autonomy evidence-build records against their hashes from the freeze. The holdout is
   checked only through MG-776's own verification.
5. The run manifest's run_environment block records the per-run environment:
   - the Python interpreter (home as `~`, any other absolute path only as a sha256), its executable sha256,
     version and -I;
   - TEMP/TMP and the drive layout;
   - QT_QPA_PLATFORM;
   - the MG_* and MIDIGENESIS_* names and values, never a key- or token-like one.

   Do not add credentials to those names. The freeze refuses any make program other than the Visual Studio/MSVC ninja
   or MSBuild.
6. Research recomputes the class hashes on its own and runs read-only status and diff against the execution
   worktree. Each side's result is recorded separately.
7. TEMP, TMP and TMPDIR lie outside every git checkout. cmake/msvc_env.cmake and the gate use `<main checkout>-tmp`
   (C:/GIT/MidiGenesis-tmp). A registered run refuses a temporary folder inside --root or inside any repository.
8. Recursive tools: never root grep -r, find, Grep/Glob, robocopy, du, `dir /s` or `Get-ChildItem -Recurse` at C:/GIT,
   or at the parent of the checkout in general. The holdout backup C:/GIT/MidiGenesis-holdout-backup is a sibling of
   the temporary folder C:/GIT/MidiGenesis-tmp. A cleanup or recursive scan of TEMP is rooted at the TEMP folder
   itself, never at its parent. Code that forms the TEMP path from the checkout's parent joins the fixed name only and
   never lists or walks the parent. Keep pruning out/r6-holdout as before.
9. Same-machine environment check against the freeze-environment record (research certificate B; a refusal, not a
   report). Right after the detached MG-769 freeze (T016) and before any run of record, on the freeze machine:
   `mg_evidence freeze-env --root <freeze worktree> --record docs/lab/engineering/rounds/round6/evidence-build.json
   --out <freeze record folder>/freeze-env.json` (the frozen `<bin-root>/release/mg_evidence`, the same --python or
   MG_EVIDENCE_PYTHON the runs will use). It writes freeze-env.json (schema `mg.r6.freeze_env/1`) next to the freeze
   record; it is committed in the same commit as the detached-freeze record, which names its sha256. The command
   refuses (exit 7, named reason, no file written) when Python does not start or its version or sha256 cannot be read,
   ucrtbase cannot be read on Windows, configurations.release has no compiler or make_program, --root is not its own
   repository, or the record's source_commit is not --root's HEAD. freeze-env.json holds no time field.
   Before each run of record (mechanical; research ruling 2026-12-09, via the PM): rerun `mg_evidence freeze-env`
   with the same arguments and the same frozen binary into a temporary path OUTSIDE every repository, and compare it
   field by field with the committed freeze-env.json over the PINNED fields:
   `python_interpreter_sha256`, `python_version`, `python_isolated`, `ucrtbase`, `crt_mode`, `math_runtime`,
   `compiler`, `make_program`, `root_head`, `evidence_build_sha256`.
   Any difference in a pinned field, or a refusal of the rerun, means the run is not started (or is stopped) and is
   recorded `not_run` with the reason `environment_mismatch` and every differing field (name, committed value, rerun
   value); the comparison output is kept in the run notes. The run manifest's `run_environment` is also checked:
   `python_interpreter_sha256` and `python_version` equal freeze-env.json's, `python_isolated` is true and
   `env_PYTHONDONTWRITEBYTECODE` is "1".
   REPORTED ONLY (printed when they differ, never a refusal): `python_interpreter` (the path fact) and
   `env_PYTHONDONTWRITEBYTECODE_operator_shell`, plus `env_TEMP`, `env_TMP`, `drives`, `env_QT_QPA_PLATFORM` and the
   MG_* and MIDIGENESIS_* `variables`. A TEMP inside a repository is still refused by the runner (item 7, safeguard 5).
   This is a runbook rule; `mg_evidence run` does not load freeze-env.json itself (the in-run check is on the
   post-experiments sweep list, item 17, and may land before the runs only if it is gated with the candidate).
   No Python, compiler or Windows runtime update is installed on the machine of record during the evidence window;
   if one happens anyway, this check catches it. `mg_evidence reproduce` lists every run_environment field that
   differs between the committed and the re-run manifests in its report's `run_environment` block (informational,
   never a failure).
10. Which command starts a run of record, and its time bounds (owner 2026-12-09 "approved recommended", option (a); no code change).
    A run of record starts through `mg_evidence run-all --only Exx` (the frozen `<bin-root>/release/mg_evidence`,
    with --root, --bin-root and --out as in items 1-3), or through a direct `mg_evidence run` of that entry. Never
    through the operator wrapper's `op run` or `op plan`: they start the whole entry (template `runner` /
    `runner-dry-run`: run_experiment.py on the entry) as one child with the operator's 900 s child bound (op-cli.md
    Templates; `kChildTimeout` in tools/evidence/op.h), and stop it there with no retry. On the candidate build the dev
    dry runs of E06 and E29 take 1961 s and 2574 s (runner-slim.md, serial run 2026-12-09), so both would be stopped
    partway, and a paid entry would be stopped after spending.
    Bounds on the run-of-record path:
    - whole entry: `run-all` stops an entry after 7200 s (the per-entry timeout handed to mg_evidence_poll;
      `--test-entry-timeout` is test only and never used on a run of record). A direct `mg_evidence run` has no
      whole-entry bound;
    - each studio call inside an entry: 300 s (a slower call is recorded as `timeout` for that call, never resent);
      evidence and legacy children 900 s; MCP batches 300 s;
    - an entry stopped by the 7200 s bound is recorded `not_run` / stopped with its reason and is not rerun
      automatically; any rerun is a decision recorded in the deviation log.
    The operator wrapper's other verbs (catalog, version, studio, replay) keep the 900 s child bound; it fits them.
    Changing the `runner` templates' bound is a code change and a new candidate (option (b)), not part of this note.
    Runbook additions (research ruling 2026-12-09, via the PM), because these runs do not go through the operator
    wrapper and so have no op transcript:
    - a plain operator log per entry, committed with the run notes: the exact command line, start and end times in
      EST, the exit code, the sha256 of the run folder's manifest and the freeze-env compare result (item 9). This
      takes over the op transcript's provenance role; replay is not needed for exploratory use;
    - one run per entry at a time, enforced by the operator (in place of mg.r6.experiment.lock/1): no two runs write
      the same run folder;
    - a whole-entry or per-call timeout is recorded as a failed attempt with its spend and is never resent
      automatically.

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
