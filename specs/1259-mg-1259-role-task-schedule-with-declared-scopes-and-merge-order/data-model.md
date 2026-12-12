# Data model: MG-1259

RoleScheduleEntry { key, role, tracks (vector<string>, empty = all), firstBar, lastBar (1-based inclusive), mergePosition (1..n) }
RoleSchedule { entries }

Validation order (first failure returned):
1. orch.schedule.duplicate: repeated key.
2. orch.schedule.scope: firstBar < 1 or lastBar < firstBar.
3. orch.schedule.merge_order: positions are not exactly {1..n}.
4. orch.schedule.overlap: entries a, b (merge order) with intersecting tracks and bars; message names both roles,
   the shared tracks ("all tracks" when both are empty) and bars "<lo>-<hi>".
runScheduledBatch adds: 5. orch.schedule.unscheduled: a job key without an entry or an entry without a job.
Then jobs are sorted by merge position; each job's scope = IngestScope::bars(role, firstBar, lastBar, tracks).
