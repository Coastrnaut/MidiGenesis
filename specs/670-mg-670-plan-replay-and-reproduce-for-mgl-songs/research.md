# Research: Plan replay and reproduce (MG-670)

## R1 Recorded output
- Decision: the recorded output is the SMF of `midigenesis mgl compile --out` (export version 3); the replay calls the
  same functions (loadPlanSource, compile, compositionToSmf V3, writeSmf).
- Rationale: one path means a mismatch is a real reproducibility failure, not a second exporter's difference.
- Alternatives: comparing score JSON (rejected: the recorded artefact of experiments is the SMF hash).

## R2 Per-track hashes
- Decision: sha256 of each MTrk chunk of the written SMF; the name is the chunk's first track-name meta event.
- Rationale: per-track listing without re-parsing to a composition; tracks map 1:1 to SMF chunks of format 1.

## R3 Build provenance
- Decision: this build from `mg::thisBuild()`; a stored revision's build from `ws::revisionProvenance`; match on
  compiler, /fp mode, build type and engine version; any "unknown" gives `unknown`.
- Rationale: R6-003 provenance is the agreed build identity (clarification Q1).

## R4 MCP
- Decision: `plan.replay` beside the mgl tools, read-only, source text in (no path argument).
- Rationale: MCP tools never take paths (server instructions); agents pass the plan text they hold.
