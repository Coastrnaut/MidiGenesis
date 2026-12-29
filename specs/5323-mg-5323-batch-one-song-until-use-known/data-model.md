# Data model: A song batch makes one song at a time until it knows what one song uses

No file format changes.

| Thing | Fields | Rule |
|---|---|---|
| `UsageEstimate` (memory only) | `fiveHour`, `from`, `songs` as before; new: `full` | `full` counts the songs behind `songs` whose record has the class `ok` or the state `replied` |
| Use known | from the arm and the estimate | `usage_points_per_song` is set, or `full > 0` |
| Full reading had (memory, one check) | yes, no | see plan, step 2 |
| Event `usage_wait_own` (existing) | cell, `waiting`, figures, `estimate_five_hour`, `from`, `going` | one per waiting song number for this rule |

## States of the next song

| Five-hour figure | Use known | Songs under way | Result |
|---|---|---|---|
| in the reading | no | 0 | MG-4573's check with the estimate there is, then it starts |
| in the reading | no | 1 or more | waits until fewer are under way, then every check again; a booked one is refused and the run pauses |
| in the reading | yes | any | MG-4573 as before |
| none, full reading had | - | any | as before (MG-3770; with an estimate MG-4573 pauses) |
| none, or too old, no full reading | - | any | the run pauses, `factory.usage_unknown` |

A song that ends without a figure, in whatever state, leaves "use known" at no: row 1 for one job, row 2 for the others.
