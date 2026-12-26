# Research: MG-4612

- Decision: swap the layers and mark denials. Rationale: the swap alone keeps the text through `refusedText` (audit.cpp:461).
  Alternatives: only the mark (works for the chain audit but the persistent audit would still see `r.ok`); code-prefix matching
  (rejected, `provider.malformed` is shared); the owner's other choice, naming the opt-in case in the guide (not taken).
- Decision: validation sits inside both record layers and above budget. Rationale: records see the denial, budget still books usage.
