# Research: MG-2641 part 1

- Decision: measure the songs read back from the V3 export. Rationale: that is the file the person receives; the MG-674
  gate was proved on in-memory songs only. Alternative: in-memory songs (already covered by core.r6_recheck_gate).
- Decision: name MG-1279's check as the AC-5 proof and register it once more. Rationale: it already runs
  `studio song create --accept-plan-value` with planted failures; a copy would add nothing. Alternative: a new program.
- Decision: no product change. Rationale: the re-check's key rule is notes-only (MG-1054) and its inputs are two songs
  and the brief, so a model statement cannot reach it; the test proves this on the file.
