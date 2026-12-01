# Research: MG-488 Context minimization

Sources: S438 (ICO data minimisation), S437 (OWASP LLM02:2025), S441 (Anthropic, mitigate prompt injection: least
privilege, JSON-encoded untrusted content).

## Decision 1: scope decides what is necessary
- Decision: the task's selection (tracks and bars) decides the shared notes; everything else is a summary only when opted in.
- Rationale: S438 says to identify the minimum needed for the purpose and hold no more. A scoped task's purpose is its selection.
- Alternatives: the whole-song MG-179 summary every time (rejected: more than needed); notes of the whole song (rejected).

## Decision 2: private material excluded first, metadata never read
- Decision: private tracks and regions are filtered before any other step, and only counts remain. The metadata map is never read by the builder.
- Rationale: S437 recommends least privilege and redaction before processing. Code that never reads a field cannot leak it.
- Alternatives: redact private notes after building (rejected: easy to miss a path).

## Decision 3: refuse raw media in the shared privacy layer
- Decision: a deterministic detector in the privacy layer that every chain has. The refusal is local, and nothing is sent.
- Rationale: S441 recommends limiting the model's access to sensitive data. Raw audio and files are never needed for symbolic composition.
- Alternatives: strip silently (rejected: hides data loss from the caller); detect only in the studio (rejected: other paths would bypass it).

## Decision 4: JSON-encoded context
- Decision: the context is compact JSON. User-authored strings (shared titles, names, constraints) are JSON strings.
- Rationale: S441 notes that JSON encoding gives unambiguous delimiters between data and instructions.
