# Contract: the tooltips of the network modes

Place: Models panel, list **Network mode** (`networkMode`).

| Entry | Before | After |
|---|---|---|
| Offline (no network) | "Nothing leaves this computer, and work that is already running is stopped. A model on this computer can still be found when you look for it." | "The studio sends nothing, and work that is already running in it is stopped. A model on this computer can still be found when you look for it. A song batch that was started from the command line goes on sending to Anthropic; to stop it, run factory stop with its run folder." |
| Local only (this machine) | "Only a model on this computer or on an approved local server is used. Claude Code is refused, and stopped when it is running, because it sends to Anthropic." | the same, then "A song batch that was started from the command line goes on sending to Anthropic; to stop it, run factory stop with its run folder." |
| Approved remote providers (HTTPS allowlist) | none | none |
