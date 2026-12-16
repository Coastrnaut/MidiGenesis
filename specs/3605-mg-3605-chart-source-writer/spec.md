# MG-3605 · Write chart source from supplied events

## Scenarios

A client has note events but no chart. The writer returns a complete chart with the requested lane and all other lanes retained. A reviewer can instead replace a lane in a particular section of an existing chart without changing its shared patterns. The output is a proposal. No project or original source is modified.

## Requirements

- FR-1. Accept integer note records shared with generator results through MCP and the CLI. Do not infer notes, quantize or apply swing twice.
- FR-2. Require an explicit dialect and lane. New charts require a length. Revisions require a section ordinal and matching source digest.
- FR-3. Bind each replacement to one section and lane. Keep all other source lines, including repeated pattern definitions, and preserve existing controls.
- FR-4. Refuse malformed, out-of-range, overlapping same-key or lossy events. Return provenance and verify re-expansion before exposing source.

## Success criteria

SC-1. Both dialects preserve exact note tuples, ordered lane names and silent lanes. The CLI and MCP share one writer.
SC-2. A stale digest, invalid scope or failed readback returns no candidate. Rejecting a proposal requires no undo.
SC-3. Old charts without a take still pass the archival tests.
