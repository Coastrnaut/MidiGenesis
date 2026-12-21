# Research: MG-1200

> Scope amendment 2026-12-21 (spec.md, lead decision): the journal family is out of scope, retired by cf1b87619f. Everything
> here about governance.r6_journal_*, KPT-* and JAT-* is the record of the design built in 43c1f1a30f, not a requirement.

## R1 Can a planted root be copied and still run?

- **Decision**: the fixture plants the template once and runs the reference on a copy of it; shards copy the same
  template. The planted tree holds a git repository, the frozen record and copied binaries under `tmp()/bin`.
- **Rationale**: if any absolute path inside the tree pins it to its first location, the fixture's own reference on the
  copy fails (KPT-000), so the problem is caught where it is cheapest.
- **Proof per copy (build engineer review)**: equal freeze manifest hash and `git rev-parse HEAD` between template and
  copy; absolute .git paths (worktree `.git` files, `objects/info/alternates`) refused; modification times kept, because
  a freeze check may compare them (`file(COPY)` keeps them, `copy_directory` does not; std::filesystem::copy does not
  promise it either, so the copy sets each file's last-write time from the source).
- **Fallback**: one planting per shard with the shared labels and reference root only (saves the reference run, not
  the planting); recorded as a deviation in evidence/.

## R2 Filtered runs and failed setups

- **Decision**: FIXTURES_SETUP `r6_journal_reference` on `governance.r6_journal_reference`; FIXTURES_REQUIRED on the 8
  shards and on governance.r6_journal_atomic.
- **Rationale**: `ctest -R kill_points_5` adds the setup automatically; a failed setup makes dependents "Not Run",
  which CTest counts as failed (non-zero exit), so the gate fails. To confirm with a planted failure (review item 2).
- **Alternatives**: DEPENDS (orders but does not pull the setup into a filtered run; rejected).

## R3 KPT-005

- **Decision**: once in the fixture, identical planting/reference/comparison; a bad verdict fails the fixture itself
  (review), so dependents are Not Run; shards only read and print the recorded verdict.

## R4 8 shards or 4

- **Decision**: 8, accepted only after `--repeat until-fail:20 -j 24` beside a build; else 4 (review item 3).
- **Rationale**: each kill-and-resume cycle is timed against the live process tree; more shards mean more concurrent
  trees. Only `_3` stays RUN_SERIAL and holds every timing-sensitive point (old shard 3's 15, the set that failed under
  load; MG-1197 reason), at or under today's ~170 s; `_7` runs in parallel (review). Over ~170 s: two serial shards of at
  most ~85 s each.

## R5 Catalog: direct start vs shell

- **Decision**: `mg::platform::runCommand(exe, args, {captureStderr=false})` for every example whose arguments
  runCommand can quote; it returns exit -1 for an unquotable argument, and every example whose arguments contain cmd.exe
  metacharacters (`% ^ & | < > ! "`) keeps the `_popen` path (review item 4). The list is printed by the test
  (`shell examples: N`) and recorded in evidence/.
- **Thread safety (build engineer review)**: today runCommand switches the process's current directory for a call
  (documented single-threaded). It is changed to pass the working directory and environment overrides to the child at
  creation (CreateProcessW lpCurrentDirectory/lpEnvironment on Windows; posix_spawn with a chdir file action, or
  fork+chdir+exec, elsewhere) and never to set process-wide state (no current_path, SetEnvironmentVariable/putenv or
  SetErrorMode per call); its temporary files get unique names per call. Proven by `core.platform_run_command_threads`
  (4 threads, own cwd and env each). Existing callers keep exit codes and output bytes.

## R6 Catalog pool size and key ring

- **Decision**: 4 workers (the 4-helper-process rule); examples of `keys` commands and any example whose params name
  the key-ring ledger run on lane 0 in catalog order, because MIDIGENESIS_KEYRING_TEST_PREFIX and _LEDGER are one shared
  store for the process.

## R7 Census sharding

- **Decision**: `--songs A-B` (1-based, inclusive); old name 1-6, `_2` 7-12, `_3` 13-18, `_4` 19-24; each shard its own
  work dir `r6_studio_script_kill_census[_N]` and report. Child program unchanged (review item 4: #2(c) out).
- **Check**: the current report (r6_studio_script_kill_census.txt of the gate worktree) shows a partial per-line state
  for every song, so each shard's sensitivity check holds; T-task confirms from the report before splitting.

## R8 Deferred rows

- #6-#9 and the journal_resume/torn_record reuse: deferred until the post-step-1 gate's cost data (and MG-1203) put them
  on the tail (review items 1 and 5).
