# Research: MG-4610

- Decision (2026-12-30): the branch's `intents.jsonl` isn't taken over. Rationale: MG-5228's `started.jsonl` has the same line, the same lock per call and the same reader; both together would name one call twice.
  Alternative: replace MG-5228's record by this one (rejected: MG-5228 passed its gates with it, and older data would need two readers).
- Decision: `reply_saved` in the call record, a new field. Rationale: `reply_kept` is a word already (src/qt/claude_cli_provider.cpp).
- Decision: the words of the Claude API route for the same state. Rationale: the owner approved them (MG-5231, text 3), and the state is the same.
- The decisions about task sends moved to MG-4789. The older research about the line's place is on `feat/mg-4610-cli-intent` (d8fcbb18d9).
