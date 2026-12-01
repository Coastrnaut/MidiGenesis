# Contract: legacy import (MG-333)

## Command

```text
midigenesis_ws import [SOURCE] --into DIR [--journal FILE] [--format mgproj|midi|mgl] [--title TEXT] [--seed N] [--json]
```

- SOURCE format from `--format` or extension: `.mgproj` -> mgproj; `.mid`/`.midi` -> midi; `.mgl`/`.json` -> mgl.
- At least one of SOURCE or `--journal`.
- DIR missing or empty; SOURCE and journal must not be DIR or inside it.
- Output (`--json`): `{"ok":true,"workspace":id,"main":{"revision","sequence","scoreHash","format","fileName",
  "sourceSha256"},"recovered":{...}|null,"dropped":[{"where","what"}],"warnings":[...]}`.
- Exit: 0 ok; 2 usage/unknown format; 3 source unreadable or wrong file; 5 plan errors or journal without a complete
  snapshot; 7 target not empty / source inside target.

## Library (`midigenesis/workspace/legacy_import.h`)

See plan.md "Interfaces". `importLegacy` refuses (`ws.import.not_empty`) when the service holds more than the
initial version, so it can never add to or overwrite an existing song.

## Documented unsupported fields

| Format | Reported as dropped |
|---|---|
| `.mgproj` v1 | any JSON key the score model does not read (JSON Pointer path) |
| MIDI | SysEx events, unsupported meta events, unmatched note-offs, dangling note-ons, importer warnings |
| MGL | nothing is dropped (plan kept attached); compile warnings are listed |
| Journal | earlier snapshots and a torn tail (only the last complete snapshot is imported) |
| All | v1 undo history (never persisted), the recovery journal's timestamps, file paths |
