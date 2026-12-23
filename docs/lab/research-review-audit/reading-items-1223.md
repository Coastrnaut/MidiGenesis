# Open research items that need only reading or counting (R127, 2026-12-23)

Branch research-runs127, from origin/research/paper at 5752e5fe50. Work tables: `C:/GIT/MidiGenesis-tmp/research-r/R127/`.

## Plan of the one count that needs a plan (RP-359; written 18:45 EST, before any value was computed)

Data: the stored pools of RP-568 (`runs-12/run/pass1`, nothing is run again): seven plans with 200 seeds and four objectives, and the
first 200 songs of six presets on the preset's own terms. My rankers must first give the stored order of the program for all 200 seeds.

1. **Order stability.** For each ranker: the share of pairs among seeds 1-100 that keep their order when seeds 101-200 join. Pairs with
   equal values are counted apart. Also: how many of the best 10 of seeds 1-100 are still ahead of the other 90, in the same places.
2. **Quality against variety by pool size.** Pools of 25, 50, 100 and 200 seeds, as disjoint blocks (8, 4, 2, 1), averaged: best weighted
   score; for the best 10, their mean score and their mean distance from each other, against 10 taken at random.
   Distance = Euclidean over objective values, each divided by its standard deviation in the 200. Description only, no pass value.
3. **Planted cases.** A ranker that sorts by id must give 100% kept pairs; one that sorts by the distance to the pool's mean must give less.
   Ten copies of one song must have distance 0.
