# Contract: output headroom (MG-2380)

`outputHeadroom(window, estimatedInput, requestedOutput)` - pure, no I/O. Lines:
- fits: "output headroom: L of W tokens left after an estimated input of K; the requested R fit"
- short: "output headroom: L of W tokens left after an estimated input of K; the requested R do not fit (short by S)"
- no limit: "output headroom: L of W tokens left after an estimated input of K; no output limit stated"
- unknown: "output headroom: unknown (no context window stated); estimated input K tokens, requested R"
