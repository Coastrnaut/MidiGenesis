# Data model: MG-5404

## OwnedBars (in memory)

| Field | Meaning |
|---|---|
| `begin`, `end` | the ticks of the range, end not included |
| `beginIsLine` | `begin` is a bar line after bar 1's: early first notes of the first bar belong here |
| `endIsLine` | `end` is a bar line and a bar follows: early first notes of that bar do not belong here |

## Phrase change (`regenerate_phrase` and `replace_motif` in a patch)

| Field | Values | Absent |
|---|---|---|
| `early_notes` | 0 = start tick, 1 = early-note rule; another value is refused with `mgl.tx.schema.type` | 1 in a request, 0 in a stored change |

Reading and writing a stored patch gives the same bytes.

## Settings of an evolution run (second step)

`earlyNotes` inside `evolution` of `campaign.json`, the same values; another value is refused with `campaign.bad_evolution`. Absent in a stored
campaign means 0. A new campaign gets 1 and stores it.

If `campaign.json` is there but can't be read, the run is refused with `campaign.config_invalid` and the file stays as it is. A staged
campaign whose number differs from the folder's is refused with `campaign.config_mismatch`; a plain one was refused so already.

## Waiting proposal and kept candidate

| Where | Field | Absent |
|---|---|---|
| proposal, in memory only | `earlyNotes`, 0 or 1 | 0 |
| kept candidate (`mg.candidate/2`) | `earlyNotes`, written only when it is not 0; another value is refused with `candidate.record` | 0 |

The field is not part of the text that gives a candidate its id. An edited version of a candidate takes the number of its parent.
