# Contract: sounds of a file, order at a tick, ports

## Sounds at import (option on)

1. Own program at tick 0: kept.
2. Otherwise the last program at tick 0 on the part's port and channel, over all tracks in file order.
3. Otherwise, with a late program: none is written at tick 0.
4. Otherwise the sound of the part's name or piano as preview, never written (MG-3552).

Option on: `midigenesis_ws import`, `midigenesis_ws reimport`, the draft re-import, the studio window's Import MIDI, `midigenesis export`.
Every other reader: off, and byte for byte as before.

## Order at one tick after 0

Bank select before program in the given order: bank selects and programs in the given order, then controllers, pitch bend, pressure as given
by kind. Otherwise program, controllers, pitch bend, channel pressure, poly pressure. Tick 0: as before (MG-3921 orders it at export).

## `midigenesis_ws export DIR --out FILE.mid [--ports N]`

| Song | `--ports` | Result |
|---|---|---|
| no part from the second port | any | FILE.mid, bytes as before |
| a part from the second port, plan fits N ports | N | one port: FILE.mid; more: FILE-port1.mid ... |
| a part from the second port, plan needs M > N | N (default 1) | exit 6, `export.channels.needs_ports`, names `--ports M`, nothing written |

`--json` has `files` (name, bytes) when the plan was used. `--ports` with another format or outside 1 to 32: exit 2.
