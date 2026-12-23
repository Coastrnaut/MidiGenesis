# Contract: edit a kept candidate as a child

## Command line
`midigenesis_ws candidate edit DIR --id ID --from FILE [--branch B] [--note TEXT] [--json]`
- Success, exit 0. Text: `kept candidate <child id> as a child of <parent id> on <branch>; the song was not changed`.
  JSON: `{"ok":true,"child":"...","parent":"...","branch":"..."}`.
- Refusals: `error: CODE: words` (JSON `error.code`, `error.message`), exit by the code's usual value; nothing kept.
  Unknown or damaged id: `candidate.unknown`. Unreadable or non-JSON FILE: `ws.cli.usage` (exit 2). Song open elsewhere:
  `ws.cli.in_use`. Damage: `ws.health.corrupt` (MG-4050).

## Studio
- Kept candidates tab: button "Edit as child" (enabled for a readable, non-legacy kept candidate on a writable song; the
  tooltip names the reason otherwise).
- Candidate edit window: title "Edit kept candidate N as a child"; a roll; "Keep as child"; "Close"; a status line:
  `Kept candidate <id12> as a child of <id12>.` or `Not kept (CODE): words`.
