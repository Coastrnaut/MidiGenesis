# MG-841 (R6-265) shadow gate: plan for the lead (not run by the feature agent)

Status: **prepared, not run**. The feature agent never runs a full gate (lead safety rule 2026-12-04: no gate in a
feature slot, never slot-2, never the main checkout's evidence). The lead runs it between two scheduled batch gates.
Until then equality is proven on probe steps (governance.run_gates_worktree, governance.r6_gate_workflow_manifest_equal)
and on the recorded command strings of the six default steps (fixture from the MG-663 gate manifest).

## What it proves

Old runner (`scripts/run-gates.ps1`) and new runner (`cmake --workflow --preset gate`) on the same commit, the six
owner steps, in the same gate worktree: the two manifests have the same keys in the same order (top level, environment,
every step), the same step names, exit codes, commands and log paths (run id taken out), and every log hashes to its
recorded log_sha256. Log hashes are not expected to be equal between the two runs (real build/test logs contain times
and the second run builds incrementally); equal log hashes for identical logs are proven by the probe tests.

## Commands (Git Bash, from the main checkout, after MG-841 is merged; C = the commit to gate)

Use a dedicated shadow worktree, not slot-2 and not the lead's regular gate worktree, and warm it first so that
`build/windows-msvc/CMakeCache.txt` exists when each runner starts (both runners record `cxx_compiler`/`qt6_dir` only
when that cache exists at start; a cold worktree would give the old run fewer environment keys than the new one).

```bash
C=$(git rev-parse main)                       # or the merge commit of MG-841
W=.claude/worktrees/gate-shadow
git worktree add --detach "$W" "$C"           # skip if it exists; it must be clean and at $C
( cd "$W" && cmake --preset windows-msvc )    # warm: creates build/windows-msvc/CMakeCache.txt

# 1. old runner
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-841 -Worktree "$W" -Commit "$C"
# 2. new runner (same worktree, same commit; jobs default 24 = the old -j 24)
MG_GATE_FEATURE=MG-841 MG_GATE_WORKTREE="$W" MG_GATE_COMMIT="$C" cmake --workflow --preset gate

# 3. compare (OLD/NEW = the two run directories under .autonomy/evidence/MG-841/)
cmake -DOLD=.autonomy/evidence/MG-841/<old run>/manifest.json -DNEW=.autonomy/evidence/MG-841/<new run>/manifest.json \
      -DCOMMANDS=ON -DREPO_OLD=. -DREPO_NEW=. -P tests/r6/gate_workflow/compare_manifests.cmake
# expected: "manifest compare: OK (strict; ...)", exit 0

# 4. record acceptance on a copy of the ledger (the real ledger is untouched)
cp .autonomy/ledger.json "$TEMP/ledger-shadow.json"
MG_LEDGER_PATH="$TEMP/ledger-shadow.json" python -I scripts/ledger.py record MG-841 .autonomy/evidence/MG-841/<new run>/manifest.json
# expected: "recorded 6 checks for MG-841", exit 0
```

PowerShell equivalent of step 2: `$env:MG_GATE_FEATURE='MG-841'; $env:MG_GATE_WORKTREE=$W; $env:MG_GATE_COMMIT=$C;
cmake --workflow --preset gate` (clear the variables afterwards; a workflow reads them at every run).

Resume of a failed new run: `MG_GATE_FEATURE=MG-841 MG_GATE_RESUME=<run id> MG_GATE_WORKTREE="$W" cmake --workflow
--preset gate` (re-pins at the run's recorded commit; passed steps are skipped).

## Evidence plan

Commit both run directories under `.autonomy/evidence/MG-841/` plus the compare output
(`.autonomy/evidence/MG-841/shadow-compare.log`, its exit code and sha256) and the record output on the ledger copy
(`shadow-record.log`). Pass criteria: both runs exit 0 (or fail at the same step with the same exit code), compare
exit 0, record exit 0 with 6 checks. Any difference in a step result is a failure of MG-841 (spec "Failure that must be
detectable").

## Prepared switch (apply only after a passing shadow gate; lead decision)

1. `scripts/run-gates.ps1` becomes a wrapper that maps its parameters to `cmake -P cmake/gate.cmake`:

```powershell
param([Parameter(Mandatory=$true)][string]$Feature, [string[]]$Steps=@(), [string]$TestRegex='', [string]$Resume='', [switch]$GateWorktree, [string]$Worktree='', [string]$Commit='')
$wt = if ($Worktree) { $Worktree } elseif ($GateWorktree) { 'ON' } else { '' }
& cmake "-DGATE_FEATURE=$Feature" "-DGATE_STEPS=$($Steps -join ',')" "-DGATE_TEST_REGEX=$TestRegex" "-DGATE_RESUME=$Resume" "-DGATE_WORKTREE=$wt" "-DGATE_COMMIT=$Commit" -P (Join-Path $PSScriptRoot '../cmake/gate.cmake'); exit $LASTEXITCODE
```

2. Delete `scripts/check-repro.ps1` and `scripts/preflight.ps1` (their gate steps `repro` and `preflight` are now
   `cmake -DGATE_ACTION=repro|preflight -P cmake/gate.cmake`); `docs/architecture/portability.md` names them and needs
   the same edit. Historic manifests (MG-002, MG-007, MG-134) keep their recorded commands; their logs and hashes are
   unaffected.
3. In `tests/scripts/test_run_gates_worktree.py` drop `RunGatesWorktreeTest` (it asserts old-runner output such as
   `[run ] cmd /c exit 7`); `GateCmakeParityTest` keeps covering the same scenarios. The live old-vs-new case then
   compares the wrapper with the script and can be retired with the wrapper.
4. Switch CLAUDE.md "Gates skip Debug" and the agent briefs from `scripts/run-gates.ps1 -Steps ...` to
   `MG_GATE_FEATURE=MG-NNN cmake --workflow --preset gate` (lead-owned text), and agent build lines from
   `cmd //c start /belownormal ... -j 8` to `cmake --build --preset agent-release` / `ctest --preset agent-release`.
