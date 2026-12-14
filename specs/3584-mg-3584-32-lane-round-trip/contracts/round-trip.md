# Contract: 32-lane round trip steps (MG-3584)

| Step | Call | Must hold after |
|---|---|---|
| 1 declare | declareLanes (32 specs) | 32 IDs, names, all empty until notes added; lanes 6 and 20 stay empty |
| 2 edit | findLane("id:<lane 31>") then add a note | snapshot unchanged except lane 31's notes |
| 3 lock | setLaneLock("id:<lane 32>"), setLaneLock("Bass") | exactly lanes 2 and 32 locked |
| 4 reopen | toJson / compositionFromJson | snapshot equal |
| 5 edits | checkLocksBeforeSaving | lane 31 edit accepted; lane 32 edit refused naming 'Horn' (id n) |
| 6 export plan | planChannels 2 ports refused; 3 ports; portSongs | 3 songs of 16, 15 and 1 lanes; snapshot of the concatenation equal |
| 7 MIDI | compositionToSmf, writeSmf, readSmf | each file has its lanes + conductor |
| 8 import | smfToComposition with keepEmptyLanes | 32 lanes in order, same names, lanes 6 and 20 empty, lane 10's bend |
