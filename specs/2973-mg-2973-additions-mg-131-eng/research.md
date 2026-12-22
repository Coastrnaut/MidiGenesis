# Research: MG-2973

## Decision 1: how to plant a misalignment
- Decision: a test-only option prepends N silent frames to the rendered buffer before the WAV is encoded and the
  first non-silent frame is measured.
- Rationale: the synthetic renderer is deterministic and already within one sample; delaying the buffer is the
  smallest faithful fault (the declared onset stays, the audio moves). It mirrors the existing failAfterFile hook.
- Alternatives: a silent first note (rejected: changes the declared onset too, so it tests something else); a mock
  renderer (rejected: the export calls the renderer directly; a seam there is larger).

## Decision 2: batch package placement
- Decision: `<safe item name>_av` in the batch folder after the bundle succeeds; refusals count the item as failed.
- Rationale: keeps bundles unchanged and the batch's exit contract (6 on any failure).

## Decision 3: refused package in a batch for the test
- Decision: pre-create `<name>_av` so the export refuses with av.exists; the test checks exit 6 and no new folder.
