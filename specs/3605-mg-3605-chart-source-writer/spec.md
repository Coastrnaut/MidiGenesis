# MG-3605 · Write chart source from supplied events

## Scenarios

A client has note events but no chart. The writer returns a complete chart with the requested lane and all other lanes retained. A reviewer can instead replace a lane in a particular section of an existing chart without changing its shared patterns. The output is a proposal. No project or original source is modified.

## Offline review of supplied revisions

A reviewer can provide a pinned parent and a finite set of exact existing-event edits. CLI and stdio use the same scheduler. Up to three declared rounds compare complete bundles, investigate earlier outcomes and verify finalists. Keep conditional controls separate from ranking. Never infer an edit from the question. Return both score deltas, proof identities, skipped work and the stop reason. Neither partial work nor missing audio can authorize adoption.

## Requirements

- FR-1. Accept integer note records shared with generator results through MCP and the CLI. Do not infer notes, quantize or apply swing twice.
- FR-2. Require an explicit dialect and lane. New charts require a length. Revisions require a section ordinal and matching source digest.
- FR-3. Bind each replacement to one section and lane. Keep all other source lines, including repeated pattern definitions, and preserve existing controls.
- FR-4. Refuse malformed, out-of-range, overlapping same-key or lossy events. Return provenance and verify re-expansion before exposing source.
- FR-5. Extract by lane or unique track into section-local 480 PPQ with meter, declared key, tempos, rests and controls. Refuse boundary crossings and mismatched selection digests.
- FR-6. Expose existing-part capability and the added and removed note records. Confirm that every unrelated emitted MIDI event and ordered track survives.

## Success criteria

SC-1. Both dialects preserve exact note tuples, ordered lane names and silent lanes. The CLI and MCP share one writer.
SC-2. A stale digest, invalid scope or failed readback returns no candidate. Rejecting a proposal requires no undo.
SC-3. Old charts without a take still pass the archival tests.
SC-4. Unchanged fixture extraction and replay preserve MIDI bytes. A single manual velocity change reports exactly one removed and one added event.
