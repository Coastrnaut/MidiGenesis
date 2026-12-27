# Contract: the question and the line

The exact words are W1 to W6 in [spec.md](../spec.md).

## Studio

- The question is a message box with two buttons. Don't open is the default button and the escape button.
- Error codes of `attachWorkspace` when an older song isn't upgraded: `doc.open.cancelled` after Don't open (W3 as the message), `doc.open.upgrade_not_asked` when
  no decider is set (W4 as the message).
- The order for one opening: the question about unsaved changes, the read-only check, this question, the copy, the upgrade, the recovery question.

## Command line

- Programs: `midigenesis_ws` (writing commands, `backup`, `export` to `.mgarchive`, writing `studio` commands) and `midigenesis_ws_mcp` with a grant.
- One line (W5) on the error output, only when this opening upgraded the song itself. `midigenesis_ws_mcp` puts its name before the line, as before its other lines.
- Standard output, `--json` output and exit codes: unchanged.
