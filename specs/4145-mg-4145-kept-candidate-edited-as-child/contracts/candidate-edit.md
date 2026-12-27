# Contract: edit a kept candidate as a child

## Command line
`midigenesis_ws candidate export DIR --id ID --out FILE [--branch B] [--overwrite] [--json]` (reader W, 2026-12-23)
- Success, exit 0: the kept candidate's notes as a score file (the bytes of `export --format json`). Text: `wrote the notes of
  kept candidate N (<id>) on <branch> to FILE; edit them and keep them as its child with: midigenesis_ws candidate edit DIR
  --id <id> --from FILE`. JSON: `{"ok":true,"candidate":"...","number":N,"branch":"...","out":"..."}`.
- Refusals, nothing written: unknown or damaged id `candidate.unknown`; FILE exists without `--overwrite` `ws.cli.exists`;
  FILE inside the song folder `ws.cli.inside_workspace`. The song is opened read-only.

`midigenesis_ws candidate edit DIR --id ID --from FILE [--branch B] [--note TEXT] [--json]`
- Success, exit 0. Text: `kept candidate <child id> as a child of <parent id> on <branch>; the song was not changed`.
  JSON: `{"ok":true,"child":"...","parent":"...","branch":"..."}`.
- Refusals: `error: CODE: words` (JSON `error.code`, `error.message`), exit by the code's usual value; nothing kept.
  Unknown or damaged id: `candidate.unknown`. Unreadable or non-JSON FILE: `ws.cli.usage` (exit 2). Song open elsewhere:
  `ws.cli.in_use`. Damage: `ws.health.corrupt` (MG-4050). A FILE with the song's notes where the candidate changed them
  (none it added, one it replaced; when it only removed, all it removed; controllers and bends count like notes):
  `candidate.not_from_candidate`, naming `candidate export`. The non-JSON refusal names `candidate export DIR --id ID --out FILE`.

## Studio
- Kept candidates tab: button "Edit as child" (enabled for a readable, non-legacy kept candidate on a writable song; the
  tooltip names the reason otherwise).
- Candidate edit window: title "Edit kept candidate N as a child"; a roll; "Keep as child"; "Close"; a status line:
  `Kept candidate <id12> as a child of <id12>.` or `Not kept (CODE): words.` followed by the roll's keys (Alt+Up and
  Alt+Down switch the active track, Ctrl+Alt+Z undoes its latest change). The window opens on the first track of the
  candidate's scope.
