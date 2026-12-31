# Research

Read in the source at ab24c43b14. Nothing was run.

## D1: who stores the outcome

- **Finding**: the send runs on a worker thread, and the outcome is stored by a handler that belongs to the panel. When the panel goes, the
  handler goes with it. The request then has a send without an outcome.
- **Decision**: the worker opens its own connection to the song's file and ends the request there. The panel asks for the way to open it
  before the send, because the song may be closed afterwards.
- **Rationale**: the composer session's worker keeps its answers the same way (its own connection from the document). The record is the same.
- **Alternatives considered**: a file beside the song that is read at the next opening (a second place for the person's music, and a new
  record); keeping the panel alive until the answer (the song's store is closed before it).

## D2: storing once

- **Decision**: the panel stores only when the worker had no connection or its storing failed.
- **Rationale**: the core refuses an outcome for a send that already has one, so a second try can't add a second record.

## D3: not sent twice

- **Finding**: a new panel of the same song reads the running request as "sent, outcome unknown" and offers to send it again.
- **Decision**: the program keeps the numbers of its running requests. A send or a second send of one of them is refused before any question.
- **Alternatives considered**: a mark in the song. After a crash it would block a request that no longer runs.

## D4: closing the variant panel

- **Finding**: the panel's end waits for the generator. The offline one gets a copy of its work and touches neither the panel nor the song.
- **Decision**: for the offline engine the panel doesn't wait; work that hasn't begun isn't begun. For a provider's engine it waits as today.
- **Rationale**: the start of each variant is recorded before it runs, so a dropped one reads "interrupted" and can be continued.

## D5: end of the program

- **Finding**: the program waits for its background steps before it ends. The answer is therefore stored first, or the provider's own time
  limit ends the wait. This is read in Qt's documentation of its shared thread pool, not run.

## D6: who can send today

- **Finding**: no source file of the program gives either panel a provider. The only callers of the two setters are tests, and the variant
  panel itself for its offline engine.
