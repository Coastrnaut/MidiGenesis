# Contract: `midigenesis_ws reimport DIR FILE.mid [--branch NAME|ID] [--min-free-mb N] [--json]`

Success (exit 0): one new version on the branch.

```text
imported midi song.mid as version #3 on branch main by import (version #2 REV is kept)
not imported: midi.sysex - 1 SysEx message(s) not preserved
```

JSON: `ok`, `revision`, `sequence`, `branch`, `previous_revision`, `previous_sequence`, `author` (`import`), `source` (`file`,
`sha256`), `dropped`, `warnings`.

| Refusal | Code |
|---|---|
| song has a lock | `ws.reimport.locked` |
| file equals the current version's export | `ws.reimport.unchanged` |
| file is not readable as MIDI | `ws.import.read` |
| folder is no song workspace | `ws.cli.not_found`, `ws.cli.not_workspace` |
| song open elsewhere | `ws.cli.in_use` |
| file lies inside the workspace folder | `ws.cli.inside_workspace` |

Exit codes follow the command line's existing table: 2 usage or unknown branch, 3 file access or a file that is not readable as
MIDI (`ws.import.read`, as for `import`), 7 refused.

# Contract: `cmake -DEXPORT_DIR=<midi-export folder> -DOUT_DIR=<folder> [-DPREPARE_ONLY=ON] [-DREAPER=...] -P cmake/owner/reaper_import.cmake`

- `EXPORT_DIR` replaces `JOBS`; giving both is refused.
- Every copy is checked against the SHA-256 in `stems.json`; a difference, a missing file or two equal file names is refused and
  named.
- `OUT_DIR/inputs` must not exist yet. Nothing in `EXPORT_DIR` is changed.
- `PREPARE_ONLY=ON`: prints `reaper_import: PREPARED (N file(s); REAPER was not started)`, exit 0.
- Without REAPER: prepared as above, then `SKIPPED`, exit 4 as today.
- `DRY_RUN=ON`: checks and prints, writes nothing.
- After a REAPER run: `mg_repo_check daw-reaper-reports OUT_DIR`.
