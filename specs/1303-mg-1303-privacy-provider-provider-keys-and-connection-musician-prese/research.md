# Research: MG-1303

## R1. Key problem versus connection problem
- Decision: a pure mapping from `ConnectErrorKind` to a problem class, with the status failure only for connection problems.
- Rationale: `classifyModelsFailure` already turns 403 into NoAccess and an empty list into NoModels; the missing piece
  is who may tell the connection status. A failure the musician fixes in the key is not a connection state.
- Alternatives: filtering in `connectionConsequence` (changes MG-590's mapping for every request, not only connect).

## R2. Remedies
- Decision: a notice built on `adviseFailure`, overriding billing and overload texts.
- Rationale: keeps one source for the other kinds; the billing text today says "spend limit reached" without saying
  where to add credit; the overload text is close but the notice makes the remedy kind explicit and testable.
- Alternatives: edit `adviseFailure` texts (other callers and tests read them).

## R3. Which connection in AC-3
- Decision: the Claude Code route (see spec clarification 1).
- Rationale: it is the only connection whose enabling starts a program in a folder with a fixed command line; the MCP
  host setup (MG-198) already prints its command and roots before anything is registered.
- Alternatives: MCP host setup (already satisfied); local model server (no command is run by the studio).

## R4. Summary content and fingerprint
- Decision: work folder (same default as the invoker), program path, version, `buildCliArgs` output for the route's
  settings with placeholders, SHA-256 of the canonical text; per-call tool names stay in the existing send preview.
- Rationale: matches what the invoker really starts; placeholders keep prompts out.
