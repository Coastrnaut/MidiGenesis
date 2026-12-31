# Research: A stopped campaign keeps its work

- **Decision**: a flag set by the signal, looked at by the loop. **Why**: the campaign has had `CampaignOptions::cancel` since MG-129; only the command never set it. **Not chosen**: writing the checkpoint in the handler, which may run in the middle of anything.
- **Decision**: the second signal gets the system's answer. **Why**: one song can take seconds; a person must be able to end the program.
- **Decision**: the limits of `LoadLimits` (32, 100,000, 1 MiB) at the first reading. **Why**: they exist and `loadJson` uses them; four readers called the general parser (128 deep, 10 million values, 64 MiB) and upgraded first.
- **Not chosen**: lower general limits. Projects hold more values than plans.
- Counting, read in src/core/json.cpp: the outermost value has depth 0, and every value counts, keys don't. `{"a":[0, ...]}` with 99,998 zeros has 100,000 values and about 200 KB, less than the 256 KiB of validate.
