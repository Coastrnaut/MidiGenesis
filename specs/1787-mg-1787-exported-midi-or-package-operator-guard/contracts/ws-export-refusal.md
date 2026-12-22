# Contract: `midigenesis_ws export` extension refusal

- Exit 2; stderr `ws.cli.usage: --format mid writes .mid or .midi; the name 'take.mgproj' ends with '.mgproj', so nothing was
  written; give a matching name or leave out --format` (wording may be tuned; code and exit fixed).
- `--json`: stdout `{"ok": false, "error": {"code": "ws.cli.usage", "message": "..."}}`.
- Archive: unchanged message "the name of an archive must end with .mgarchive", exit 2.
- The target is never created or changed by a refused run.
