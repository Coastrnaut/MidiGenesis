# Data model: The status bar settles when it is narrow

Nothing is stored. One value lives in memory, inside the status bar's fit object, for as long as the bar exists.

## Fit key

What the last fit saw when it ended. Compared at the start of each fit; equal means "nothing to do".

| Part | From | Why it is in the key |
|---|---|---|
| content width | the bar's contents rectangle | the room the texts must fit into |
| for each counted widget: address, visible, size hint width, minimum size hint width | the bar's direct child widgets that are visible to it, not a size grip, not a window | the fit's sum; covers widgets without short text (the save status) and styles, which show in the size hints |
| for each opted-in control: address, full text, short text, rank, font, shown text, shown short | the controls with a full text, at any depth in the bar | the inputs of the rule, and a text set on the control from outside; the font because the width of the text not shown changes with it, which the sizes of what is shown need not reveal (reader's finding 2) |

- Taken: at the end of every fit that ran (after its own changes).
- Empty at first, so the first fit always runs.
- A bar whose fit object goes away takes the key with it.
