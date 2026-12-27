# Research: Cancel says when a request had already been sent

## Who knows whether a request had left

- **Decision**: the connection. For the Claude API and other providers the existing rule `failedBeforeSending` decides; for Claude Code it is the start of the program for this send.
- **Rationale**: the booking of a call already uses these facts, so the words and the booking can't disagree.
- **Alternatives considered**: the time of the click (a request may still wait for its turn); always saying "may be charged" (false for a question that was still open).

## Closing an earlier send

- **Decision**: the outcome event of a cancelled send gets the field `request_left`, only when it had left.
- **Rationale**: the send can be closed after a restart, when nothing else knows it. Events without the field claim nothing.
- **Alternatives considered**: a new status next to "cancelled" (every reader of the status would need a change).

## The AI song flow

- **Decision**: a flag for the current question, set by any of its at most two requests.
- **Rationale**: after a first answer that wasn't usable, a Cancel keeps the second request from leaving, but the first one was sent.
- **Alternatives considered**: storing it with the plan's record; not needed, since only the answer to the Cancel says it.

## Places that need no change

The generation in the AI song flow already says that the request in flight may be charged. A stop by a setting has its own words.
