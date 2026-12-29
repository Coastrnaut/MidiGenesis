# Contract: the texts of a stop (defaults for the owner)

One line: **found**; **run**; **kept**; **do**, **go on**.

- **found**: `cell N: ` and the failure's own text, for example "the CLI authenticated with an API key source, not the subscription" or "the cell is void (rule plugins): the session loaded a plugin".
  When the call ended for another reason: "; the call also ended with CODE: TEXT".
- **run**: "the run stops, because the next song would run the same way", or "no rule knows this failure (CODE), so the run stops".
- **kept**: "the text that came is kept in cells/NNN/attempt-K (reply-1.txt) and is not used as a song", or "no text came; the attempt is in cells/NNN/attempt-K".
- **do**:
  - `cli.isolation_void`: "switch off in Claude Code what the message names (if it names no plugin, hook, server or tool, read stream.jsonl in that folder first)"
  - `cli.api_key_source`: "the answer may have been charged to the account of that API key, so look there; take the key out of Claude Code's settings and log in with your subscription"
  - `cli.model_swap`: "check which models your login can use; another model is a new plan"
  - `cli.max_budget`: "this program sets no dollar budget, so look for one in Claude Code's settings"
  - any other: "read record.json in that folder"
  - `cli.isolation_void` with an API key in the same output: also "; it also used an API key: " and the text for `cli.api_key_source`
- **go on**: ", then start the run again: it goes on with the songs that were not sent; factory rerun --cell N sends this one again and is paid again".

**Nothing was started** (for example a program that cannot be started): `cell N: TEXT (CODE); the run stops, because the next song would meet the same; nothing was sent for this song; put right what the message says, then start the run again: it goes on with the songs that were not tried; factory rerun --cell N sends this one`. The record's next step: "nothing was sent for this song; put right what the message says, then factory rerun --cell N; factory run goes on with the cells that were not sent".

**The run had already stopped for another reason**: its message stays, followed by `; cell N also showed: TEXT`.

**A line that could not be read** beside a finding: the finding's text, then `; also, the CLI output line K is not a JSON object` (never the line itself).

The record's next step: **do**, then "then factory rerun --cell N; factory run goes on with the cells that were not sent (a rerun is paid again)".
