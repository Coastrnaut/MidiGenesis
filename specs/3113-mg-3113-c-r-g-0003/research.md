# Research: open a finding and return

## R1 What exists

- MG-2211 records a view once the person rested on it for 0.6 s, or at the next Alt+Left. A place left sooner would be lost, so the
  opening records the view shown now itself. Recording the same view twice changes nothing.
- MG-3794 lists the findings of the song shown now. Its rows name the bar but do nothing when activated.
- The panel for findings of agents has a similar signal that nothing is connected to yet. It is left as it is.

## R2 Which action opens

- **Decision**: activating the row (Enter, double-click).
- **Rationale**: the usual action of a list; no new button, key or menu entry is needed. The macOS helper for Enter in lists is used.
- **Alternatives considered**: opening on selection. Rejected: moving through the list with the arrows would scroll the roll each time.

## R3 Which place is shown

- **Decision**: the start of the finding's first bar at the left edge, its first note in the middle of the height, same zoom.
- **Alternatives considered**: fitting the finding to the window. Rejected: it would change the zoom the person chose.
