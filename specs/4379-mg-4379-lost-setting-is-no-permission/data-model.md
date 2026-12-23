# Data model: MG-4379

| Stored name | Values | Written by | Removed by |
|---|---|---|---|
| `network/mode` | `offline`, `local`, `remote` | choosing a mode | undo of a connection that had set it |
| `network/modeChosen` | true | choosing a mode; a normal close when a readable mode has no mark | as above |
| `network/modeLost` | true | after damage | choosing a mode |
| `studio/unconfirmed` | names joined by `+`: `requests`, `tokens`, `cost`, `payload`, `retention` | after damage; a save while something is still lost | the person's confirmation or new value, name by name |
| `<settings file>.damaged-N` | the bytes of the damaged file | before the first write over it | never by the program |

## States of the network mode

| Mode | Mark chosen | Mark lost or damaged text | State | Claude Code and key check |
|---|---|---|---|---|
| known word | any | no | stored | as the mode says |
| no known word | any | no | lost | stopped |
| missing | yes | no | lost | stopped |
| missing | no | no | never chosen | as today |
| any | any | yes | lost | stopped |

## A limit

| Value | Other lines of the group | State |
|---|---|---|
| number in range, 0 included | any | known (unless its name is in `studio/unconfirmed`) |
| missing | at least one, or damage | lost |
| missing | none, no damage | no limit: a new installation |
| no number, negative, out of range, a list | any | lost |
| any, with an unknown version | any | lost |

In memory: `NetworkSettings::modeLost`, `StudioProviderPrefs::unconfirmed`, `BudgetLimits::unconfirmed` (the names in plain words).
