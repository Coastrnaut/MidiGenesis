#!/usr/bin/env bash
# MG-842 (R6-266) parity harness: throwaway evidence tool, never registered with CTest (it runs PowerShell, which the
# portable rule forbids in new code and CMake). Drives scripts/agent_slot.ps1 and cmake/agent_slot.cmake through the
# same scenario list on two identical scratch repositories and compares, per step, the exit class, the normalised
# `agent_slot:` / list / pre-merge output and the slot state (branch, commit, clean/dirty, worktree count, build trees).
#
#   bash .autonomy/evidence/MG-842/parity-harness.sh <scratch dir> [<repo root>]
#
# Writes <scratch dir>/parity-ps1.txt, parity-cmake.txt and parity.diff; prints "parity: OK" when the only differing
# step is the documented CORE step (B6), otherwise "parity: DIFF" and exits 1. MG_PYTHON must name a Python.
set -u
WORK=${1:?scratch dir}
ROOT=${2:-$(git rev-parse --show-toplevel)}
: "${MG_PYTHON:?MG_PYTHON must name a Python interpreter}"
export MG_PYTHON
export GIT_AUTHOR_NAME=fixture GIT_AUTHOR_EMAIL=fixture@example.invalid GIT_COMMITTER_NAME=fixture \
       GIT_COMMITTER_EMAIL=fixture@example.invalid GIT_AUTHOR_DATE=2026-12-04T00:00:00Z \
       GIT_COMMITTER_DATE=2026-12-04T00:00:00Z
rm -rf "$WORK"; mkdir -p "$WORK"

mkrepo() {
  local d=$1
  mkdir -p "$d/scripts" "$d/cmake" "$d/.autonomy"
  cp "$ROOT/scripts/agent_slot.ps1" "$ROOT/scripts/premerge_check.py" "$d/scripts/"
  cp "$ROOT/cmake/agent_slot.cmake" "$d/cmake/"
  printf '{"features": []}\n' > "$d/.autonomy/ledger.json"
  printf 'cmake_minimum_required(VERSION 3.25)\nproject(slotprobe NONE)\n' > "$d/CMakeLists.txt"
  cat > "$d/CMakePresets.json" <<'EOF'
{
  "version": 6,
  "configurePresets": [
    { "name": "windows-msvc", "binaryDir": "${sourceDir}/build/windows-msvc" },
    { "name": "windows-msvc-core", "binaryDir": "${sourceDir}/build/windows-msvc-core" }
  ]
}
EOF
  printf '.claude/\nbuild/\n' > "$d/.gitignore"
  printf 'one\n' > "$d/file.txt"
  git -C "$d" -c core.autocrlf=false init -q -b main
  git -C "$d" -c core.autocrlf=false add -A
  git -C "$d" -c core.autocrlf=false commit -q -m c1
}

A=$WORK/ps1; B=$WORK/cmake
mkrepo "$A"; mkrepo "$B"

# run <impl> <repo> <ps1 args...> -- <cmake -D args...>
run() {
  local impl=$1 repo=$2; shift 2
  local ps=() cm=() side=ps
  for a in "$@"; do
    if [ "$a" = "--" ]; then side=cm; continue; fi
    if [ $side = ps ]; then ps+=("$a"); else cm+=("-D$a"); fi
  done
  if [ "$impl" = ps1 ]; then
    (cd "$repo" && powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File scripts/agent_slot.ps1 "${ps[@]}" 2>&1)
  else
    (cd "$repo" && cmake "${cm[@]}" -P cmake/agent_slot.cmake 2>&1)
  fi
}

normalise() {  # stdin: raw output; $1: repo path
  local r=$1 rw
  rw=$(cygpath -w "$r" 2>/dev/null || echo "$r")
  tr -d '\r' | awk 'NR>1 && /^  [^ ]/ {sub(/^  +/, " "); buf=buf $0; next} {if (NR>1) print buf; buf=$0} END {print buf}' \
    | sed -e "s#$(cygpath -m "$r" 2>/dev/null || echo "$r")#<R>#g" -e "s#${rw//\\/\\\\}#<R>#g" -e "s#$r#<R>#g" \
    | grep -oE "agent_slot: .*|^slot-[0-9]+  .*|UNTICKED [^ ]+|premerge_check check: (OK|FAIL)" \
    | sed -E -e 's/ \([0-9]+ features in scope, [0-9.]+ s\)//' -e 's/ +$//' \
    | grep -vE 'RuntimeException|\$Slot|\.\.\.$|['"'"'"] \}$' | awk '!seen[$0]++'
}
# PowerShell 5.1 repeats a thrown message in its error record (truncated copies ending in "...", the source line with
# "$Slot", the "RuntimeException" category line); the filter keeps the message once, as CMake prints it. Paths are
# compared as printed: both scripts print the platform path of a new slot.

state() {  # $1 repo
  local r=$1 n p
  for n in 1 2 3; do
    p=$r/.claude/worktrees/slot-$n
    if [ -d "$p" ]; then
      local b h c bt=""
      b=$(git -C "$p" rev-parse --abbrev-ref HEAD); h=$(git -C "$p" rev-parse HEAD)
      [ -z "$(git -C "$p" status --porcelain --untracked-files=normal)" ] && c=clean || c=DIRTY
      [ -d "$p/build/windows-msvc" ] && bt="$bt release"; [ -d "$p/build/windows-msvc-core" ] && bt="$bt core"
      echo "  slot-$n $b $h $c build:[${bt# }]"
    else
      echo "  slot-$n absent"
    fi
  done
  echo "  worktrees $(git -C "$r" worktree list --porcelain | grep -c '^worktree ')"
  echo "  branches $(git -C "$r" for-each-ref --format='%(refname:short)=%(objectname:short)' refs/heads | tr '\n' ' ')"
}

declare -i STEP=0
step() {  # step <title> <ps1 args> -- <cmake args>
  local title=$1; shift
  STEP+=1
  for impl in ps1 cmake; do
    local repo; [ $impl = ps1 ] && repo=$A || repo=$B
    local out rc
    out=$(run $impl "$repo" "$@"); rc=$?
    {
      echo "## step $STEP: $title"
      [ $rc -eq 0 ] && echo "  exit 0" || echo "  exit non-zero"
      [ "$title" = "check (failing pre-merge)" ] && echo "  exit code $rc"
      echo "$out" | normalise "$repo" | sed 's/^/  out: /'
      state "$repo"
    } >> "$WORK/parity-$impl.txt"
  done
}

both() {  # run a shell snippet in both repos (fixture edits); $1 = snippet using $R
  for R in "$A" "$B"; do (export R; bash -c "$1"); done
}

step "list (no slots)" -List -- ACTION=list
step "prepare new slot 1 with configure" -Slot 1 -Branch feat/mg-701-x -- SLOT=1 BRANCH=feat/mg-701-x
step "list" -List -- ACTION=list
step "prepare new slot 2, no configure" -Slot 2 -Branch feat/other -NoConfigure -- SLOT=2 BRANCH=feat/other NO_CONFIGURE=ON
step "list" -List -- ACTION=list
both 'printf "dirty\n" >> "$R/.claude/worktrees/slot-1/file.txt"'
step "prepare on a dirty slot (modified)" -Slot 1 -Branch feat/x -NoConfigure -- SLOT=1 BRANCH=feat/x NO_CONFIGURE=ON
step "release a dirty slot (modified)" -Slot 1 -Release -- SLOT=1 ACTION=release
step "list (dirty)" -List -- ACTION=list
both 'git -C "$R/.claude/worktrees/slot-1" checkout -- file.txt
      mkdir -p "$R/.claude/worktrees/slot-1/specs/701-mg-701-planted/checklists"
      printf -- "- [x] CHK001 ok\n- [ ] CHK002 open\n" > "$R/.claude/worktrees/slot-1/specs/701-mg-701-planted/checklists/requirements.md"
      git -C "$R/.claude/worktrees/slot-1" add -A
      git -C "$R/.claude/worktrees/slot-1" -c core.autocrlf=false commit -q -m unticked'
step "check (failing pre-merge)" -Slot 1 -Check -- SLOT=1 ACTION=check
step "release after a failed pre-merge check" -Slot 1 -Release -- SLOT=1 ACTION=release
both 'printf -- "- [x] CHK001 ok\n- [x] CHK002 done\n" > "$R/.claude/worktrees/slot-1/specs/701-mg-701-planted/checklists/requirements.md"
      git -C "$R/.claude/worktrees/slot-1" -c core.autocrlf=false commit -q -am ticked'
step "check (passing pre-merge)" -Slot 1 -Check -- SLOT=1 ACTION=check
step "release" -Slot 1 -Release -- SLOT=1 ACTION=release
step "release a missing slot" -Slot 5 -Release -- SLOT=5 ACTION=release
step "check a missing slot" -Slot 6 -Check -- SLOT=6 ACTION=check
step "slot out of range" -Slot 9 -Branch feat/a -- SLOT=9 BRANCH=feat/a
step "prepare without a branch" -Slot 3 -- SLOT=3
step "prepare reuse of the released slot" -Slot 1 -Branch feat/mg-702-y -NoConfigure -- SLOT=1 BRANCH=feat/mg-702-y NO_CONFIGURE=ON
both 'printf "u\n" > "$R/.claude/worktrees/slot-2/untracked.txt"'
step "release a dirty slot (untracked)" -Slot 2 -Release -- SLOT=2 ACTION=release
step "list" -List -- ACTION=list
step "CORE option (documented B6 difference)" -Slot 3 -Branch feat/core -Core -- SLOT=3 BRANCH=feat/core CORE=ON

diff -u "$WORK/parity-ps1.txt" "$WORK/parity-cmake.txt" > "$WORK/parity.diff"
block() { awk -v n="$2" '/^## step /{on = ($3 == n":")} on' "$1"; }
diffsteps=()
for ((i = 1; i <= STEP; i++)); do
  if [ "$(block "$WORK/parity-ps1.txt" $i)" != "$(block "$WORK/parity-cmake.txt" $i)" ]; then
    diffsteps+=("$(block "$WORK/parity-ps1.txt" $i | head -1)")
  fi
done
echo "steps: $STEP; differing steps: ${#diffsteps[@]}"
[ ${#diffsteps[@]} -gt 0 ] && printf '  %s
' "${diffsteps[@]}"
if [ ${#diffsteps[@]} -eq 0 ] || { [ ${#diffsteps[@]} -eq 1 ] && [[ "${diffsteps[0]}" == *"CORE option"* ]]; }; then
  echo "parity: OK"
else
  echo "parity: DIFF"; exit 1
fi
