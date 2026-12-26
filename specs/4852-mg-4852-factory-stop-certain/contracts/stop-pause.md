# Contract: Stop, Pause and Resume

## Runner

Before each song, in this order, at the start of the checks and once more directly before the attempt is recorded:

| Look | State | Code |
|---|---|---|
| STOP file present, or its presence can't be examined | stopped | `factory.stop_file` |
| stop requested in the window | stopped | `factory.stop_asked` |
| PAUSE file present, or its presence can't be examined | paused | `factory.pause_file` |
| pause requested in the window | paused | `factory.pause_asked` |

A wait for a usage reset looks at the same four. A run without a request object uses the files alone.

## Marks

`factory.mark_not_written` and `factory.mark_not_removed` name the mark, its full path and the reason. The command line prints them with
exit code 2, as every refusal of these commands.

## Words in the windows (defaults, for the owner)

- "Stop asked. No further song is sent; songs already started finish first."
- "Pause asked. No further song is sent until you resume; songs already started finish first."
- "The batch is stopped. No further song is sent."
- added when the mark failed: "It holds in this window only: [reason with the full path]. Another program doesn't see it."
- Resume: "[factory.mark_not_removed] The PAUSE file [path] could not be removed ([reason]). The batch stays paused; nothing was sent."
