# Research: A song batch makes one song at a time until it knows what one song uses

Read in the code at 534660689c; nothing was run.

## 1. Where the rule goes

- **Decision**: in `readUsage` (`src/ai/factory/factory_run.cpp`), under the start lock, beside MG-4573's check.
- **Rationale**: every start passes there: a new song, a rerun, a song after the reset wait, a booked song that waited for the lock. Two jobs can't pass it at once.
- **Alternatives considered**: start only one worker thread until the use is known (a rerun of a batch, a five-hour figure that appears later and a booked song would each need a
  second rule); a smaller default of `--jobs` (a person who names 8 has the same loss).

## 2. What makes the use known

- **Decision**: the plan's `usage_points_per_song`, or a figure of a song whose record has the class `ok` (an answer in full, joined or not) or the state `replied`.
  The state `held` alone isn't enough: a declined song, one cut off at the output limit and a safety stop are held too.
- **Rationale**: a failed or timed-out song can have used a part only. One such figure of 0.5 points would let eight songs go that need 4 each. For the same reason such a figure
  doesn't replace a larger planned use (ruling 531).
- **Alternatives considered**: any figure (as MG-4573's estimate has it): the case above; no figure of failed songs at all for the headroom: it would take away a
  careful figure that MG-4573 already uses.

## 3. A first song that ends without a figure

- **Decision**: the rule simply still holds: one waiting job passes the gate, the others find a song under way and wait again.
- **Rationale**: no state of its own is needed; the gate reads the folder's records each time. The records are written before `going` goes down, so the job that comes next
  sees the ended song.
- **Alternatives considered**: a guess (for example 10 points): an invented number; a pause of the run after the first song: a song of under one second or one percent
  isn't a fault.

## 4. No full reading

- **Decision**: pause with `factory.usage_unknown`, with or without an estimate, when `usageFull` throws, gives nothing or gives an invalid reading.
- **Rationale**: the code before asked for the full reading and then went on without it when no estimate existed; the figure can be 99%.
- **A source without `usageFull`** exists in tests only: the command (`factory_batch_cli.cpp`), the Run page and the ask view set both. There the source's own reading counts as full,
  a shared one or one from a reply doesn't.
- **Alternatives considered**: treat a missing `usageFull` as "no full reading": tests that hand in fixed readings would pause for a reason that can't exist in the product.

## 5. How the person reads it

- **Decision**: `print` (the command's output) and `onWaiting` (both studio views show its text until it is cleared), once per waiting song number.
- **Rationale**: the studio ignores `print`. MG-4573's own wait prints once per waiting job; seven equal lines for seven jobs would be the rule here, not the exception.

## 6. Existing tests

- **Decision**: a test on a guarded stand-in route that needs two songs at once gets a planned use per song in its arm; its checks stay as they are.
- **Rationale**: that is the product's way to go side by side from the start; the tests are about something else (stops, locks, files).
