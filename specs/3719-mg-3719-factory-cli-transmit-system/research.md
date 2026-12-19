# Research: MG-3719

Diagnosis source: MidiGenesis-tmp/x3-diag (X3 send stop 2026-12-19, 0 sent; plan folders for funk and industrial).

## R1 Where the expected bytes come from
- Decision: one shared function `cliTransmittedText(system, stdin)` in the Qt-free CLI header; the invoker, the factory route and the studio preview all call it.
- Rationale: the bug was two copies of the rule drifting (the route compared the user turn only). One rule makes divergence impossible while the check still compares real bytes.
- Alternatives: drop the system text from the transmitted side (rejected: breaks the studio's `cli.preview_mismatch`, and the check would then not cover the system text); compare hashes of the parts separately (rejected: a second rule to keep in step).

## R2 How reached_model learns that the program started
- Decision: `ClaudeCodeCliProvider` keeps `lastStarted()` (from `CliRunResult::started`) and `lastStreamModel()` (the model the stream reported, before the pinned fill-in). The factory CLI sender copies them into `SendOutcome.reachedModel` and clears `response.model` when no model was reported. The runner uses `reachedModel` when set and the old rule otherwise.
- Rationale: keeps the provider's response contract (pinned model fill-in) for its other users (studio), and changes only what the factory records.
- Alternatives: stop filling the pinned model in the provider (rejected: the studio and other callers read `resp.model`); infer from the cell record JSON (rejected: indirect).

## R3 Dry-run print
- Decision: `RunResult.cell1System`; `factory plan` prints "cell N system text (exact bytes, between the lines):" block before the existing outbound block, only when non-empty.
- Rationale: the request block keeps its exact bytes and its existing readers.

## R4 Plan hash stability
- Decision: no change to planning, pinning or file contents; only the send path and the print change. The X3 plan sha256 is recomputed by `factory plan` on a copy of the diag pool/arm before and after.
