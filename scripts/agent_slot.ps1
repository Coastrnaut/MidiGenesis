<#
  Warm build slots for worktree agents (owner, 2026-12-03: "do the first two speedups").

  A slot is a persistent git worktree under .claude/worktrees/slot-<N> whose build trees are kept between agents.
  The next agent checks out its branch in the same slot, so git rewrites only the files that differ from the previous
  checkout and the Release / core-release builds are incremental instead of cold.

    scripts/agent_slot.ps1 -Slot 2 -Branch feat/mg-612-x     # prepare: create or reuse the slot, branch from main, configure
    scripts/agent_slot.ps1 -Slot 2 -Release                  # after the lead merged the branch: detach the slot at main
    scripts/agent_slot.ps1 -Slot 2 -Check                    # before merging: pre-merge check of the slot's branch (MG-652)
    scripts/agent_slot.ps1 -List                             # slots, their branch and whether they are clean

  The lead runs -Release before deleting the merged branch (`git branch -d <branch>`); the slot and its build trees
  stay. -Core also configures the Qt-free core tree; it is deprecated for agents (B6, owner 2026-12-03: agents build and
  test only the Release tree, gates and CI build the core) and prints a warning, but still works for gate or manual use.
  A slot with uncommitted changes is refused, never cleaned. CMAKE_SUPPRESS_REGENERATION is ON in the presets,
  so this script always re-runs the configure step (cheap when nothing changed; unchanged project files are kept).

  MG-652 (RP-167 P1): -Check and -Release run `python -I scripts/premerge_check.py check --branch HEAD --base <Base>
  [--feature MG-NNN]` in the slot (feature id from a `feat/mg-NNN-...` branch name). -Release refuses to release the slot
  when the check fails (stale gated spec/plan/checklist, open checklist item), so the check is part of the lead's merge
  step. The Python interpreter is `python` unless MG_PYTHON names another one.
#>
param(
    [int]$Slot = 0,
    [string]$Branch = '',
    [string]$Base = 'main',
    [switch]$Release,
    [switch]$Check,
    [switch]$List,
    [switch]$Core,
    [switch]$NoConfigure
)
$ErrorActionPreference = 'Stop'
$root = (git rev-parse --show-toplevel).Trim()
$slotsDir = Join-Path $root '.claude/worktrees'

function Get-SlotPath([int]$n) { Join-Path $slotsDir ("slot-$n") }

function Test-SlotClean([string]$path) {
    $dirty = git -C $path status --porcelain --untracked-files=normal
    return [string]::IsNullOrWhiteSpace(($dirty | Out-String))
}

if ($List) {
    Get-ChildItem -Directory $slotsDir -Filter 'slot-*' -ErrorAction SilentlyContinue | Sort-Object Name | ForEach-Object {
        $b = (git -C $_.FullName rev-parse --abbrev-ref HEAD).Trim()
        $clean = if (Test-SlotClean $_.FullName) { 'clean' } else { 'DIRTY' }
        $built = if (Test-Path (Join-Path $_.FullName 'build/windows-msvc/CMakeCache.txt')) { 'built' } else { 'cold' }
        '{0}  {1}  {2}  {3}' -f $_.Name, $b, $clean, $built
    }
    exit 0
}

if ($Core) {
    # B6 (owner, 2026-12-03): agents no longer build or test the Qt-free core presets; gates and CI build the core tree.
    Write-Warning 'agent_slot: -Core is deprecated for agent slots (B6: agents do not build the core presets; gates and CI do). The core tree is still configured for gate or manual use.'
}
if ($Slot -lt 1 -or $Slot -gt 8) { throw 'agent_slot: -Slot must be 1..8' }
$path = Get-SlotPath $Slot

function Invoke-PremergeCheck([string]$path) {
    $py = if ($env:MG_PYTHON) { $env:MG_PYTHON } else { 'python' }
    $branchName = (git -C $path rev-parse --abbrev-ref HEAD).Trim()
    $checkArgs = @('-I', (Join-Path $path 'scripts/premerge_check.py'), 'check', '--repo', $path, '--branch', 'HEAD', '--base', $Base)
    if ($branchName -match '^feat/mg-(\d{3,})-') { $checkArgs += @('--feature', ('MG-' + $Matches[1])) }
    & $py @checkArgs | ForEach-Object { Write-Host $_ }
    return $LASTEXITCODE
}

if ($Check) {
    if (-not (Test-Path $path)) { throw "agent_slot: slot-$Slot does not exist" }
    $rc = Invoke-PremergeCheck $path
    exit $rc
}

if ($Release) {
    if (-not (Test-Path $path)) { Write-Output "agent_slot: slot-$Slot does not exist"; exit 0 }
    if (-not (Test-SlotClean $path)) { throw "agent_slot: slot-$Slot has uncommitted changes; refusing to release it" }
    $rc = Invoke-PremergeCheck $path
    if ($rc -ne 0) { throw "agent_slot: pre-merge check failed for slot-$Slot (exit $rc); the slot stays on its branch" }
    git -C $path checkout --detach $Base | Out-Null
    Write-Output "agent_slot: slot-$Slot released (detached at $Base); its build trees are kept"
    exit 0
}

if (-not $Branch) { throw 'agent_slot: -Branch is required to prepare a slot' }

if (-not (Test-Path $path)) {
    git worktree add --detach $path $Base | Out-Null
    Write-Output "agent_slot: created slot-$Slot at $path (first build in this slot is cold)"
} elseif (-not (Test-SlotClean $path)) {
    throw "agent_slot: slot-$Slot has uncommitted changes; finish or commit that work first"
}

# -B resets an existing branch of that name to the base; git only rewrites files that differ, so mtimes of unchanged
# sources (and therefore the incremental build) are kept.
git -C $path checkout -B $Branch $Base | Out-Null
Write-Output ("agent_slot: slot-$Slot on branch $Branch from $Base ({0})" -f (git -C $path rev-parse --short HEAD).Trim())

if (-not $NoConfigure) {
    Push-Location $path
    try {
        cmake --preset windows-msvc | Out-Null
        if ($LASTEXITCODE -ne 0) { throw "agent_slot: configure failed in slot-$Slot" }
        if ($Core) {
            cmake --preset windows-msvc-core | Out-Null
            if ($LASTEXITCODE -ne 0) { throw "agent_slot: core configure failed in slot-$Slot" }
        }
    } finally { Pop-Location }
    Write-Output "agent_slot: configured; build with: cmake --build --preset windows-msvc-release -j 16"
}
