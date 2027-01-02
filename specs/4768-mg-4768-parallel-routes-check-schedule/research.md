# Research (MG-4768)

## R1 Where the check belongs

**Decision**: in `runParallelBatch`, after its existing refusals and before the workers start. **Rationale**: all product calls end there,
and a route added later cannot go round it. **Alternatives**: a call at each route (what was forgotten once can be forgotten again); moving the
routes to `runScheduledBatch` (it replaces the declared scope of each job, which would change results).

## R2 The whole song

**Decision**: also check all windows before the skeleton draft. Each window counts with its own bars. **Rationale**: the workflow runs several
batches; a pair in the last one would be found after the others were paid for. **Alternatives**: check each stage's batches when the stage
starts (too late for the money already spent).

## R3 Ringing notes

`windowScope` extends a window's declared bars to the last bar its notes ring into. Windows of one part run in two turns (even and odd), so two
windows of the same turn meet only if a note rings over a whole window. **Decision**: such a window goes to the next batch of the same turn.
**Rationale**: refusing would stop songs that work today; ignoring it would keep the pair the check is for. **Alternatives**: declare only the own
bars (the result check would then quarantine the ringing note).

## R4 Tests of the later conflict rule

Some checks run two jobs with overlapping bars on purpose, to test how results are merged. **Decision**: `ParallelOptions::allowDeclaredOverlap`,
off by default, last field. No option, window or tool sets it.

## R5 Planting a pair

Side by side: two jobs. Realisation: the plan language refuses two parts of one name (`mgl.sem.duplicate_name`), so a test seam
`RealisationOptions::declaredScope` changes what a task declares. Its second call runs a single job for the whole song, so no pair can
exist there; the check still runs on it. Whole song: the windows come from the song itself, and two parts of one name already collide on their
keys, so a test seam `FullSongOptions::planWindows` replaces the window list.
