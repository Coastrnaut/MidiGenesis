# Research: stopping a running send

## D1: close after the end, not at once

- **Decision**: after "Stop the request and close" the window stays until the send has ended.
- **Rationale**: only then are the outcome, the call number and the saved file known.
- **Alternatives considered**: closing at once and reporting later (rejected: the caller waits for this window's result).

## D2: a stop is repeated until the send has ended

- **Decision**: the window repeats the stop while it waits.
- **Rationale**: MG-4439 found that a stop before Claude Code has started is lost. Stopping twice does nothing more than once.
- **Alternatives considered**: one stop (rejected: the window could wait for the full answer).

## D3: one sentence from the transport

- **Decision**: the transport says what became of the request, since only it knows whether something went out.
- **Rationale**: the AI panel and the brief part then say the same thing.
- **Alternatives considered**: a guess in the panel from the call number (rejected: wrong for the Claude API).

## D4: the question goes when the send ends

- **Decision**: the open question closes without an answer when nothing is left to stop.
- **Rationale**: a late "Stop" would close the window over an answer that has just arrived.
- **Alternatives considered**: leaving it open (rejected for the reason above).
