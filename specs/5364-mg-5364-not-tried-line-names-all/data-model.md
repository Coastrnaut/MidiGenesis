# Data model: The not-tried line names every grammar item

Nothing is stored. Two lists exist while the command runs.

| Name | Content | Rule |
|---|---|---|
| Settings not tried | the 32 words of [contracts/output.md](contracts/output.md) | sorted, no word twice, the same for every plan |
| Settings not tried for a plan | the 32 words and `PARAM name` for each PARAM that its engine doesn't have | sorted, no entry twice |

A tried number gets the kind "end of a ramp": place `/sections/N/energy_to`, text `section S ENERGY TO`, range 0 to 1, 11 even values and its own.
