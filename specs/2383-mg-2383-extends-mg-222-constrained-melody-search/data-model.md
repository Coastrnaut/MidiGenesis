# Data Model: MG-2383

| Entity | Fields | Rules |
|--------|--------|-------|
| Bounded oracle space | std::vector<MelodyProblem>, fixed order: cell count 1..3, then pitch-set index per cell (odometer), then leap 0,1,2,4, then repeats true,false | size 2,064 |
| Oracle verdict | bool feasible; first satisfying line in odometer order when feasible | exhaustive; no pruning |
| MarkovSetReport.shared | {corpus index, expectation index} | equal interval lists, both >= 2 pitches |
| MarkovSetReport.copies | {walk, corpus, walkStart, corpusStart} | W-1 equal consecutive intervals; earliest per pair |
| MarkovSetReport.walkHeld | {walk, expectation index} | equal whole interval lists |
| clean | true iff all three lists are empty | |
| window W | int, default 8 | W < 2 -> markov.bad_window |
