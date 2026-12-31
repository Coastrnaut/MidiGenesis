# Data model: following the roll's track

No stored data changes. Shared selection fields used: selected tracks (sorted ids), active track (0 or one of them), bar range, notes.

| Roll move to | Selected before | After |
|---|---|---|
| 0 (none) | any | unchanged |
| a selected track | {A, B}, active A | {A, B}, active B |
| an unselected track | {A, B} or {A} | {C}, active C |
| the active track again | any | unchanged, no notice |
