# Research: MG-1368

- Decision: mark the last block of the declared stable turn. Rationale: a breakpoint caches everything before and
  including its block; the declared turn is the end of the part that repeats across calls of one conversation.
  Alternatives: mark the last turn (the fail mode: it changes every call and costs a cache write each time).
- Decision: the tool loop declares the turn. Rationale: it is the one place that knows which turns it appended.
- Decision: record only on the Claude route. Rationale: the local route sends no marker (MG-1330), so recording one
  would be untrue.
- Provider limit: up to 4 cache breakpoints per request (provider documentation as used by MG-1330); 3 used here.
