# Contract: flow steps and failure texts (test-internal)

| Row | Steps (in order) | Planted failure text starts with |
|-----|------------------|----------------------------------|
| W7-43 | per action: hide dock, trigger, dock visible, song unchanged | `panel <dock> not visible` |
| W7-47 | trigger planner; dialog open; 3 rows; song unchanged on open; apply ok; one undo step; collisions = after; undo restores | `apply refused` |
| W7-54 | missing library + SoundFont, source FluidSynth; trigger Play; status names oscillator; banner visible; transport playing | `no fallback banner` |
| W7-67 | seed; store candidate; trigger decisions; 1 candidate; preview safe; accept; main new head; window song = main; +1 note | `accept refused` |
| W7-118 | no-Qt PATH: non-zero within 30 s; empty plugins: stderr names the platform plugin, then non-zero or stopped at its fatal-error box within 30 s; guide names both | `studio started` (complete copy) |
