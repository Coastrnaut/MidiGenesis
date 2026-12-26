# Research: what is said about a stopped call

## D1: one sentence from the transport

- **Decision**: the transport says what became of the request.
- **Rationale**: only it knows whether something went out. The AI panel and the brief part then say the same thing.
- **Alternatives considered**: a guess in the panel from the call number (rejected: wrong for the Claude API).

## D2: no sentence when it isn't known

- **Decision**: a result without that knowledge carries no sentence.
- **Rationale**: a wrong "nothing was sent" is worse than silence.
- **Alternatives considered**: "it may have been sent" everywhere (rejected: it would also stand after a window closed before Send).

## D3: the reply before the raw stream

- **Decision**: when both exist, the reply file is named.
- **Rationale**: the reply is what the person paid for; the raw stream helps only when there is none.
- **Alternatives considered**: naming both (rejected: two paths in one status line).

## D4: what moved to MG-4936

The question at closing, the repeated stop and the wait for the end were planned here first. Ruling 324 replaced the question. The rest is
specified in MG-4936.
