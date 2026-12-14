# Contract: lane layouts and empty-lane import (MG-3581)

## declareLanes

| Input | Result | Song |
|---|---|---|
| 0..32 valid lanes | IDs in layout order, each new, non-zero and distinct | one empty track per lane appended |
| 33 or more lanes | `lane.too_many`: `a lane layout holds at most 32 lanes; this one has <n>` | unchanged |
| a program outside 0..127 | `lane.invalid`: `lane <k> '<name>': instrument <p+1> is outside 1..128` | unchanged |

## smfToComposition with keepEmptyLanes

| File track | Option off | Option on |
|---|---|---|
| index 0 of format 1 (conductor) | as before | as before, never a lane |
| index >= 1, named, no notes or controls (a lone tick-0 program change is not a control) | dropped | empty lane at that position |
| index >= 1, unnamed, empty | dropped | dropped |
| with notes | as before | as before |
| format 0 | as before | as before |
