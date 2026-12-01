# Research: MG-489 Provider response isolation

Sources: S439 (OWASP LLM01:2025), S440 (OWASP LLM05:2025), S441 (Anthropic, mitigate prompt injection), S442
(Anthropic, define tools), S443 (RFC 8259), S444 (JSON Schema validation 2020-12).

## Decision 1: zero-trust output layer shared by every chain
- Decision: isolation runs in the outermost validation layer that every factory chain has.
- Rationale: S440 says to treat the model as any other user and validate output before it reaches backend functions. One layer means no path can forget.
- Alternatives: validation in each consumer (rejected: easy to miss a path).

## Decision 2: offered tools are the allowlist; inputs validated against their schema
- Decision: a call to a tool not offered in the same request is denied, and inputs must match the offered schema.
- Rationale: S442 says tools are declared in the request with a JSON Schema input. S439 recommends least privilege and keeping privileged functions in code.
- Alternatives: accept any registered tool (rejected: widens privilege).

## Decision 3: explicit bounds
- Decision: limits on text bytes, tool calls, input bytes, depth, string length, array length and object members.
- Rationale: S443 section 9 allows implementations to limit size, depth and string length. S444 offers bounding keywords for schemas, and the global bounds cover schemas that omit them.

## Decision 4: deterministic marker screen as one layer
- Decision: a fixed list of injection phrases and chat-template tokens, denied in text, arguments and structured values.
- Rationale: S439 recommends input and output filtering and segregating untrusted content, and notes that no method is foolproof. S441 describes classifier screens, which would cost an extra model call. A deterministic list is free, testable and conservative, and it sits behind the allowlist, locks and user approval.
- Alternatives: a model-based classifier (rejected: cost, nondeterminism, needs another provider call).
