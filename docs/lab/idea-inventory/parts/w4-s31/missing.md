# w4-s31 missing and partly done ideas

All rows duplicate ideas already inventoried from C09.json and review-round5-C09.json; this file adds the screening citations.

## Recovery and durability
- R-IDEA-23100 (partly done): crash-state replay and power-fault checks of the save path; only process kills and torn WAL are tested.
- R-IDEA-23102 (partly done): restore real revision histories exactly and record what produced each state, including sampling settings.
- R-IDEA-23105 (partly done): newer archive refused clearly by an older app; plain table description shipped inside the archive.

## Concurrent editing and branches
- R-IDEA-23101 (partly done): race many writers (CLI, MCP, agents) on one project; only the two-writer race is tested.
- R-IDEA-23103 (missing): measure the conflict rate of draft-branch merges.

## Portability
- R-IDEA-23104 (partly done): export on one machine, import on another, compare hashes.

## Literature process
- R-IDEA-23106 (missing): find lawful copies of works excluded only for lack of full text, or record the reason.
