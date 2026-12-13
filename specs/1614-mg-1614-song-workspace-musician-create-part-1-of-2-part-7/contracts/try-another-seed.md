# Contract: Try another seed

Button `variantTrySeed`, after the results table in Tab order. Enabled when: a duplicate row is selected, Generate is enabled,
the job's engine, profile and model are the chosen ones, fewer than 3 same results for that duplicate.

| Outcome of the new variant | Status text |
|----------------------------|-------------|
| other notes than every stored variant of the task | "Seed S gave a different variant." and the new job is selected |
| same notes, offline, fewer than 3 | goes on with the next unused seed |
| same notes, offline, third | "N other seeds gave the same notes as ...; this engine may not use the seed here. ..." |
| same notes, provider | "Seed S gave the same notes as variant V of job J. ..." |
| refused, failed, not run, cancelled | "The variant with seed S was not stored (state)." |
| no comparison key | "Seed S gave a variant that cannot be compared." |
