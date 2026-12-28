# Research: A factory pause names the songs already sent

## Where the sentence is replaced

- **Decision**: in one place after the check between two songs, and at the two places where the wait for a reset sets a message.
- **Rationale**: about ten messages end with "nothing was sent". Each is right when no song was sent, so the messages stay and only their end depends on the count.
- **Alternatives considered**: passing the count into every message (larger change in a file that MG-4562 changes too); removing the words (then a start without a song says less than today).

## What counts as sent

- **Decision**: a song counts from the moment its attempt starts and is taken back when its request turns out not to have left.
- **Rationale**: a halt can happen while other songs are under way; they were sent. The runner already knows for each attempt whether it reached the model.
- **Alternatives considered**: the existing count of started attempts (it includes refused ones); reading the stored records (they also hold earlier starts).

## Other commands and the studio

- **Decision**: only the command for several batches passes a count on. The studio's two pages and `factory run` start one batch at a time.
- **Rationale**: every caller of the runner was read; none of the others starts it more than once for one request of the person.
