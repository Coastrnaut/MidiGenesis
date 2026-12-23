# Data model: MG-4379

| Stored name | Values | Written by | Removed by |
|---|---|---|---|
| `network/mode` | `offline`, `local`, `remote` | choosing a mode | undo of a connection that had set it |
| `network/modeChosen` | true | choosing a mode; a normal close when a readable mode has no mark | as above |
| `network/modeLost` | true | after damage | choosing a mode |
| `studio/unconfirmed` | names joined by `+`: `requests`, `tokens`, `cost`, `payload`, `retention`, `backup` | after damage; a save while something is still lost | the person's confirmation or new value, name by name (`backup`: with MG-4380) |
| `damage/copy` | the copy's name | writing a damaged file anew when the person was not told yet | the message that names it |
| record: file `<settings file>.stored`, or the value `protectionStored` outside the groups (registry, property list) | names joined by `+`: `mode`, `limits`, `payload`, `backup`; the file has one line with an end; anything else means all four | storing a mode (`mode`), saving the Provider studio (`limits`, `payload`), a normal close for what is there and readable | undo of a connection, name `mode` only |
| `<settings file>.damaged-N` | the bytes of the damaged file | before the first write over it | never by the program |

## States of the network mode

| Mode | Mark chosen | Mark lost or damaged text | State | Claude Code and key check |
|---|---|---|---|---|
| known word | any | no | stored | as the mode says |
| no known word | any | no | lost | stopped |
| missing | yes, or named in the record | no | lost | stopped |
| missing | no, and not in the record | no | never chosen | as today |
| any | any | yes | lost | stopped |

## A limit

| Value | Other lines of the group | State |
|---|---|---|
| number in range, 0 included | any | known (unless its name is in `studio/unconfirmed`) |
| missing | at least one, or damage, or named in the record | lost |
| missing | none, no damage, not in the record | no limit: a new installation |
| no number, negative, out of range, a list | any | lost |
| any, with an unknown version | any | lost |

## The backup settings

| `backup` in the marks | In the record, and no `backup/…` line left | Backups |
|---|---|---|
| no | no | as set |
| yes | any | made, never deleted |
| no | yes | made, never deleted |

In memory: `NetworkSettings::modeLost`, `StudioProviderPrefs::unconfirmed`, `BudgetLimits::unconfirmed` (the names in plain words).
