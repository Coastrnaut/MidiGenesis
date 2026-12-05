# MG-842 (R6-266) switch-over: agent_slot.ps1 to cmake/agent_slot.cmake (prepared, not applied)

Lead override 2026-12-04: agent_slot.ps1 is in live use for slot-1..8, so this feature leaves it byte-identical. The
lead applies the steps below after a check, at a moment when no slot is mid-merge (slots in use keep working: both
scripts produce the same git state, parity.md). Every step is reversible with `git revert`.

## 1. Check first (5 minutes)

```bash
git switch main && git pull --ff-only          # or the merge commit of MG-842
MG_PYTHON="$(command -v python)" bash .autonomy/evidence/MG-842/parity-harness.sh "$TEMP/mg842-parity"
# expected: "steps: 20; differing steps: 1", "## step 20: CORE option ...", "parity: OK", exit 0
ctest --preset windows-msvc-release -R "^governance\.r6_agent_slot_" -j 2
# expected: 2/2 passed
# the real slots, read-only, both listings must be equal:
powershell -NoProfile -File scripts/agent_slot.ps1 -List > "$TEMP/list-ps1.txt"
cmake -DACTION=list -P cmake/agent_slot.cmake > "$TEMP/list-cmake.txt"
diff "$TEMP/list-ps1.txt" "$TEMP/list-cmake.txt" && echo "list: same"
# (on Windows PowerShell output may end in CRLF: compare with `diff --strip-trailing-cr`)
```

## 2. Commands for the lead (after the switch)

| Before | After |
|---|---|
| `scripts/agent_slot.ps1 -Slot N -Branch <b>` | `cmake -DSLOT=N -DBRANCH=<b> -P cmake/agent_slot.cmake` |
| `scripts/agent_slot.ps1 -Slot N -Check` | `cmake -DSLOT=N -DACTION=check -P cmake/agent_slot.cmake` |
| `scripts/agent_slot.ps1 -Slot N -Release` | `cmake -DSLOT=N -DACTION=release -P cmake/agent_slot.cmake` |
| `scripts/agent_slot.ps1 -List` | `cmake -DACTION=list -P cmake/agent_slot.cmake` |
| `-Base r`, `-NoConfigure` | `-DBASE=r`, `-DNO_CONFIGURE=ON` |
| `$env:MG_PYTHON` | `MG_PYTHON` (unchanged); after the mg_ledger cutover: `-DPREMERGE_COMMAND="<bin>/mg_ledger;premerge"` |

The pre-merge arguments stay `check --repo <slot> --branch HEAD --base <BASE> [--feature MG-NNN]`; when mg_ledger
premerge lands, confirm it accepts them unchanged (plan A3) or adjust `_slot_premerge` in a new MG id.

## 3. Wrapper for scripts/agent_slot.ps1 (until the close feature removes it)

Replace the whole file with (same parameters; precedence List, Check, Release, prepare as in the old script; exit code
passed through):

```powershell
<# Wrapper over cmake/agent_slot.cmake (MG-842, R6-266); removed by the scripts close feature. Same parameters as before. #>
param([int]$Slot = 0, [string]$Branch = '', [string]$Base = 'main', [switch]$Release, [switch]$Check, [switch]$List, [switch]$Core, [switch]$NoConfigure)
$action = if ($List) { 'list' } elseif ($Check) { 'check' } elseif ($Release) { 'release' } else { 'prepare' }
& cmake "-DACTION=$action" "-DSLOT=$Slot" "-DBRANCH=$Branch" "-DBASE=$Base" "-DNO_CONFIGURE=$([int][bool]$NoConfigure)" "-DCORE=$([int][bool]$Core)" -P (Join-Path (git rev-parse --show-toplevel).Trim() 'cmake/agent_slot.cmake'); exit $LASTEXITCODE
```

## 4. Edits that go with the wrapper (same commit)

- tests/r6/process/test_premerge_freshness.py `SlotRelease`:
  - `test_release_calls_check_statically` reads the ps1 text (`if ($Release) {` ... `Invoke-PremergeCheck`); point it at
    cmake/agent_slot.cmake (`if(ACTION STREQUAL "release")` ... `_slot_premerge`) or drop it (governance.r6_agent_slot_refusals
    covers release-after-failed-check with the real premerge_check.py).
  - `test_release_refused_on_stale_slot` copies only premerge_check.py and agent_slot.ps1 into its temporary repository;
    also copy cmake/agent_slot.cmake to `cmake/` there.
- CLAUDE.md, "Warm build slots" paragraph: `scripts/agent_slot.ps1 -Slot N -Branch <branch>` ->
  `cmake -DSLOT=N -DBRANCH=<branch> -P cmake/agent_slot.cmake`; `agent_slot.ps1 -Slot N -Release` ->
  `cmake -DSLOT=N -DACTION=release -P cmake/agent_slot.cmake`; `-List` -> `cmake -DACTION=list -P cmake/agent_slot.cmake`;
  "(the gate, CI and `agent_slot.ps1` configure explicitly)" -> "(the gate, CI and the slot script configure explicitly)".
- docs/lab/engineering/rounds/round6/process-rules.md section 1: the two `scripts/agent_slot.ps1 -Slot N -Check` /
  `-Release` lines -> the cmake commands above.
- The lead's agent brief (scratchpad r6-agent-brief.md) and ROSTER notes, if they quote agent_slot.ps1.
- docs/lab/process/** (scripts inventory, consolidation plan) is research-owned: send the research session a one-line
  note instead of editing it.

## 5. Rollback

`git revert <switch commit>` restores the PowerShell script and the docs; cmake/agent_slot.cmake and its tests stay.
