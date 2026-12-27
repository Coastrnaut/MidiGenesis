# Research: MG-2497

## R1 Where the line goes
Decision: a pinned text in the roll's own guide label batch at the bottom-left (the top-left holds the key and chord labels, the MG-414 banner and the MG-1562 isolation line). Rationale: the roll is drawn by one Qt-free draw list in both hosts; the keyboard strip (PianoKeyboardWidget, 64 px wide) is too narrow for the words and has no text layer. Alternative: paint in the keyboard strip (rejected: width, and a second paint path for one line).

## R2 Bar numbers
`KeyChange::bar` is 0-based (score.h:114-118; `TimeMap::barToTick`; `BarPosition::bar` is 0-based, time.h:42-45). People see bar 1 first, so the text shows `bar + 1`. The MG-425 fixture `{3, A minor}` starts at tick 5760 and is shown as "bar 4".

## R3 Spoken text
Decision: a separate `describeKeySource` appended by `guideText`, leaving `describeGuides` and MG-425's exact-text checks unchanged. Alternative: change `describeGuides` (rejected: it rewrites a passed feature's expectations for no gain).
