# Data model: MG-1100

## Volume
- path (one of the 8 + reserve), audience, sections, `## Sources` list (paths from MG-1099's disposition list with
  "merged" target = this volume).

## CommandBlock
- file, line, fence tag (`sh` | `powershell` run; `mgl` validated; `text` ignored), expected outcome (exit code; the
  line after the block `<!-- expect: exit 0 -->` or a named output file), candidate SHA checked.

## ComposerExample
- version, seed, steps (command blocks), printed `sha256` of the MIDI result.

## CheckReport (build tree, not committed)
- per block: file, line, status ok | failed | not_run, reason; summary `docs commands: ok=<n> failed=<n> sha=<sha>`.
