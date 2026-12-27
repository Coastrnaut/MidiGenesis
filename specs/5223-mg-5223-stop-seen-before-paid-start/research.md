# Research: MG-5223

No open question was left by the spec. The choices, from reading the code at b520fe3526 and the runs in C:/GIT/MidiGenesis-tmp/slot4-next/unsaved-two-jobs.md.

## How does a job learn of another job's reply while it reads the usage?

- **Decision**: a count of songs whose reply has come and that are not closed; a start waits until it is zero.
- **Rationale**: the job with the reply cannot set the stop, because the reader holds the start lock. And for most kinds the stop is known only when the song is
  closed: after one more usage reading, after the record is written, after the comparison with the song before. The count covers every kind with one rule, so a
  kind added later cannot be forgotten.
- **Alternatives considered**:
  - A flag "a stop is known", set per kind before the lock. Smaller, but the repeated error, the changed model, the unwritable record and the unsettled usage are
    known only under the lock or after the reading, and every new kind would need its own line.
  - Reading the usage without the start lock. Then two jobs read at once, and a reading would no longer be newer than every started song (`sendsSeen`).
  - Only a second look at the halt. It does not help: the other job is still waiting for the lock and has not set it.

## Why look at everything again, not only at the halt?

- **Decision**: the whole look, before and after the reading.
- **Rationale**: STOP, PAUSE, Offline and a takeover can come during the reading too. MG-3910's wait for the reset already looks at STOP and PAUSE again after its
  reading, so this is the rule used there.
- **Consent**: checked today only before the reading, so it moves into the look.
- **Cost**: a few file checks; with a USD cap also the records of the run folder once more.

## What does the wait cost?

- **Decision**: accept it, without a time limit of its own.
- **Rationale**: a song takes minutes. The closing takes milliseconds with a shared reading (300 s, MG-3929) or a reading from the reply's own event. A reading that
  fails leads to a pause today as well. The longest case is in the spec's Clarifications: about 21.5 minutes (4 x 300 s and 3, 30, 60 s; `kUsageReadTimeoutSeconds`,
  `kUsageRetryWaitsMs`). The command's reader takes one reading at a time (src/cli_ws/factory_host.cpp :144), so a start waits for a running reading already today, without a
  line. That is why the line comes with this feature.

## How can a test be red every time without the repair?

- **Decision**: signals in both directions through one test-only callback, no time as a condition.
- **Rationale**: the old CLI test depended on which of two songs ended first, and was red in 3 of 5 runs in slot-4.
- **Alternatives considered**: waiting for a line in events.log. The line for an unsaved reply is written under the lock, so without the repair it never comes, and
  other kinds write no line at that point.
