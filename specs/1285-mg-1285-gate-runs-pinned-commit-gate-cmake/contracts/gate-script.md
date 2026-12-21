# Contract: gate script

## Option

`-DGATE_SCRIPT_PINNED=ON`: set by the hand-over. In worktree mode the script that runs must equal the pinned commit's
`cmake/gate.cmake` (line ends ignored), else: `Gate refused: GATE_SCRIPT_PINNED is set but this script is not the one of <commit>`.

## Output

One line per hand-over: `[gate] handing over to <worktree>/cmake/gate.cmake (sha256 <hash>)`.

## Refusal of an old commit

`Gate refused: the gate script of <commit> cannot take over (no cmake/gate.cmake with GATE_SCRIPT_PINNED). Start the gate
from a checkout at that commit.`

## Manifest

`"build": { ..., "commit": "...", "clean_tree": true, "gate_script_sha256": "<64 hex>", ... }`

## Evidence check

- `<manifest>: build.gate_script_sha256 is missing (required for runs from 20261224T000000Z)`
- `<manifest>: build.gate_script_sha256 is not a lower-case SHA-256`
