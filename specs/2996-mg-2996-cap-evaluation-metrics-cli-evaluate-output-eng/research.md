# Research: MG-2996

- R1 "CLI evaluate output". Decision: `studio analyze --all`, the block where repetition is judged (MG-1264 `melody.looping`). Alternatives: metric values (rejected: CHART inputs, needs a ruling).
- R2 Marked repetition source. Decision: the MG-3677 occurrence sidecar (`occurrence` trace keys carry the written root event). Rationale: it already exists per exported chart song and is kept beside the score, so the score bytes are unchanged. Alternatives: MGL harmony repeat groups (only chords, not lead notes).
- R3 Join. Decision: sidecar `midi_sha256` must equal the input file; notes match by midi_id through `positionNotes`. Rationale: refuses mismatches instead of guessing.
- R4 Loop-filled rule. Decision: sounding bars >= 16 and distinct bars under half; uncalibrated convention, advisory, like `kLoopingBarCopies`. Not a registered metric (decision 325: no registry rows).
- R5 CHART: no CHART input read or changed by the planned part.
