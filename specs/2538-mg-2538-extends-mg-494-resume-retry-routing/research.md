# Research: interrupted sessions and run traces

## How an interrupted session is recognised

- Decision: the record of the last session in the project (MG-331): not held by a process and not marked as released. The library list
  uses the same rule.
- Rationale: it is the only trace that a stopped process leaves, and reading it writes nothing.
- Alternatives considered: a "compose running" mark (a second record that can disagree with the first).

## Which drafts are unfinished

- Decision: active drafts whose newest version was stored since that session started.
- Rationale: compose stores one draft per batch; a draft cannot tell by itself whether the next batch was to follow.
- Alternatives considered: read the draft names (they are not a promise of any interface).

## What the trace is made of

- Decision: stored attempts with their journal entry, candidate, proposal and decision, and the records of durable tool loops.
- Rationale: these records are written before and after each send already; the trace adds no record.
- Alternatives considered: the decision log of `studio auto` (MG-762), which covers one mode and has its own reader.

## The two retry rules

- Decision: one table in the guide; a check reads the table and asks both rules for every kind of failure.
- Rationale: MG-177 proposed a general retry with growing waits; MG-341 and MG-372 later allowed only what cannot have been processed. The
  code already follows the later rule, the texts are spread over three specs.
