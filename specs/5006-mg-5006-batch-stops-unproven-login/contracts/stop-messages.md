# Contract: the texts of a stop (defaults for the owner)

Whole sentences: **found**, **stop**, **kept**, **do**, **go on**.

- **found**: `Song N: ` and the failure's own text, for example "the CLI authenticated with an API key source, not the subscription." or "the cell is void (rule plugins): the session loaded a plugin."
  When the call ended for another reason: "; the call also ended with CODE: TEXT".
- **stop**: "The batch stops, because the next song would go the same way.", or "No rule knows this failure (CODE), so the batch stops."
- **kept**: "The text that came is in cells/NNN/attempt-K (reply-1.txt); it is not used as a song.", or "No text came; the attempt is in cells/NNN/attempt-K."
- **do**:
  - `cli.isolation_void`: "Switch off in Claude Code what is named above. If nothing is named, look in stream.jsonl in that folder."
  - `cli.api_key_source`: "This answer may have been charged to the account of the API key: check there. Remove the key from Claude Code's settings and log in with your subscription."
  - `cli.model_swap`: "Check which models your login can use. For another model, make a new plan."
  - `cli.max_budget`: "This program sets no dollar budget: look for one in Claude Code's settings."
  - any other: "Read record.json in that folder."
  - `cli.isolation_void` with an API key in the same output: also "It also used an API key." and the text for `cli.api_key_source`
- **go on**: "Then start the run again: it sends the songs that are left. `factory rerun --cell N` sends this one again, and you pay again."

**The program ended before the stop** (FR-013): the next start gives the same message, for the first such song; the others follow as below. Two things differ:
- after **found**: "This is from an earlier start, not from this one."; **stop** is then "The batch stops, so that you can check it first." (an unknown failure keeps its own sentence)
- the stored output can't be read: **kept** is "The output is in cells/NNN/attempt-K; whether text came is not known.", **do** is "Check in Claude Code which login, plugins and hooks it uses."

**The stop can't be marked as told**: at the end, also "This stop comes again at every start until FILE can be read and written.", FILE being cells/NNN/attempt-K/recovery.json or events.log.

**Nothing was started** (for example a program that cannot be started): "Song N: TEXT (CODE). The batch stops, because the next song would meet the same. Nothing was sent for this song. Put right what the message says, then start the run again: it sends the songs that are left. `factory rerun --cell N` sends this one." The record's next step: "nothing was sent for this song; put right what the message says, then factory rerun --cell N; factory run goes on with the cells that were not sent".

**The run had already stopped for another reason**: its message stays, followed by "Song N also showed: TEXT.", or by "; song N also showed: TEXT" behind a message without a full stop.

**A line that could not be read** beside a finding: the finding's text, then `; also, the CLI output line K is not a JSON object` (never the line itself).

The record's next step: **do**, then "Then start the run again: it sends the songs that are left. factory rerun --cell N sends this one again, and you pay again".
