# Data model: The usage is shown before a send (MG-4439)

Nothing new is stored. The states of the window:

| State | Send | Next |
|---|---|---|
| no consent, no figures | on | Send: question; yes: reading |
| reading | off | shown; failed; stopped (window closed, or figures entered) |
| shown, at most 10 minutes old | on | Send: the guard, then the send |
| shown, older | on | Send: reading |
| failed | on | Send: reading |

A stopped reading is a line of the usage log with the code `cli.usage.read_stopped`; `possible_send` is true when the program had started.
