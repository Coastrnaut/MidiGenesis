# Contract: cmake/agent_slot.cmake command line

```text
cmake [-DACTION=prepare|release|check|list] [-DSLOT=1..8] [-DBRANCH=<branch>] [-DBASE=<ref>] [-DNO_CONFIGURE=ON]
      [-DCORE=ON] [-DPREMERGE_COMMAND=<program;args>] [-DCONFIGURE_PRESET=<preset>] -P cmake/agent_slot.cmake
```

| ps1 | CMake | Default |
|---|---|---|
| `-Slot N` | `-DSLOT=N` | none (required except list) |
| `-Branch b` | `-DBRANCH=b` (ACTION prepare) | none (required for prepare) |
| `-Base r` | `-DBASE=r` | main |
| `-Release` / `-Check` / `-List` | `-DACTION=release` / `check` / `list` | prepare |
| `-NoConfigure` | `-DNO_CONFIGURE=ON` | OFF |
| `-Core` | `-DCORE=ON` (warning only, no core configure: B6) | OFF |
| `$env:MG_PYTHON` | `MG_PYTHON` environment variable (default command) | python on PATH |
| (none) | `-DPREMERGE_COMMAND=...` | `<python>;-I;<slot>/scripts/premerge_check.py` |

Exit codes: 0 success (including release of a missing slot); 1 every refusal; `check`: the pre-merge command's code.

Standard output lines (same text as the ps1):

- `agent_slot: created slot-N at <path> (first build in this slot is cold)`
- `agent_slot: slot-N on branch <b> from <base> (<short sha>)`
- `agent_slot: configured; build with: cmake --build --preset windows-msvc-release -j 16`
- `agent_slot: slot-N released (detached at <base>); its build trees are kept`
- `agent_slot: slot-N does not exist` (release)
- list: `slot-N  <branch|HEAD>  clean|DIRTY  built|cold`

Refusal texts (standard error, exit 1):

- `agent_slot: -Slot must be 1..8`
- `agent_slot: slot-N does not exist` (check)
- `agent_slot: slot-N has uncommitted changes; refusing to release it`
- `agent_slot: pre-merge check failed for slot-N (exit <rc>); the slot stays on its branch`
- `agent_slot: -Branch is required to prepare a slot`
- `agent_slot: slot-N has uncommitted changes; finish or commit that work first`
- `agent_slot: configure failed in slot-N`
- `agent_slot: unknown ACTION '<a>' (prepare, release, check, list)` (CMake only; the ps1 has switches)
