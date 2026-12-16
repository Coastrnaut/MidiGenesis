# Research

## R1 New job or longer job
- Decision: a new job with one variant. Rationale: a job's count and seeds are fixed in its stored request.
- Alternatives: a service method that adds a row (changes the stored format).

## R2 Which seed
- Decision: the first unused number after the largest seed of the job; used = seeds of all jobs of the task.
- Rationale: predictable, and never a seed the person has already heard.

## R3 Repeat
- Decision: at most 3 seeds per duplicate offline, one per use with a provider. Rationale: spec FR-005 and FR-006.

## R4 After a same result
- Decision: show the earlier job again with its row selected. Rationale: the new job alone would read "distinct", because
  that mark compares only within one job.
