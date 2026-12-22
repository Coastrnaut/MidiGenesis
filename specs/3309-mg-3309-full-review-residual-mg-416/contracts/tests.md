# Contract: backlog.mg_3309 tests (mg_studio_tests test_held_space_stop <slot>)

| CTest | slot | passes when |
|---|---|---|
| backlog.mg_3309.ac01 | heldSpaceStops | keyboard: on, off at focus-out; release adds nothing; next press/release on, off; destroy while held: on, off. Strip: focus-out cancels with "focus_lost", release changes nothing, next press active; a strip destroyed while Space holds a key stops it with "destroyed" (review 2026-12-22) |
| backlog.mg_3309.ac01_planted | heldSpaceStopsPlanted | the keyboard with the focus-loss stop reverted keeps sounding; the oracle names it |
