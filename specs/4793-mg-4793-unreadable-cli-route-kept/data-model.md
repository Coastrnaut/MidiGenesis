# Data model: Claude Code settings file

| State | When | Claude Code | Writing |
|---|---|---|---|
| none | no file | off | allowed |
| readable | schema 1, every value allowed | as stored | allowed |
| unreadable | see below | off, reason kept | refused |

Unreadable, with the reason the person sees:

| Reason | When |
|---|---|
| it can't be opened | the file is there but cannot be opened or read |
| it is damaged | not whole JSON, no object, or no schema of this file |
| a newer version of MidiGenesis wrote it | schema `mg.studio_cli_route/` with another number |
| this version does not know the value of <name> | a wrong kind of value in `program_path`, `model`, `effort`, `proof_run`, `chosen`, `pause_limit_percent`, `size_limit_bytes`, `personal_call_cap`, `personal_calls_started`, `consents` or `settings_log`; an unknown proof run; a negative count |
| the value of <name> is missing | no `chosen`, `pause_limit_percent`, `personal_call_cap` (null is "no cap"), `personal_calls_started` or `proof_run` |
| the sentence about the limit | a pause limit, cap or size limit that is not allowed |

Changes of state: every action of the person reads the file again. unreadable → readable when the file is repaired; unreadable →
none when it was renamed; readable → unreadable when another program wrote it.

"Chosen or unknown" is yes when the route is on, or when the file is unreadable and it is not a version 1 file that holds
`"chosen": false`.

The count of calls in use, and the one written, is the higher of the file's and the window's.
