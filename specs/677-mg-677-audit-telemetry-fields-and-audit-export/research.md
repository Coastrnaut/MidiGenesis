# Research: Audit telemetry fields and audit export (MG-677, R6-043)

## R1 Where the telemetry values come from
- Decision: a run-level declaration (`SessionAudit::localModel`) set by the host, stamped on `local` records only.
- Rationale: MidiGenesis sends no probe request (capability_probe is always `not_probed`); the declaration mirrors the
  MG-657 model selection, which is set the same way. Unknown stays `unknown`.
- Alternatives: query the LM Studio model listing from the core (rejected: network in core, probe request); parse the
  model id for a quantisation suffix (rejected: a guess).

## R2 Format version
- Decision: stay at version 2; new fields are additive and read with defaults.
- Rationale: bumping to 3 would make every older build refuse new audits (`audit.version`); MG-657 added fields the
  same way.
- Alternatives: version 3 (rejected for the reason above).

## R3 Export format
- Decision: JSON lines, canonical (sorted keys) per line, calls sorted by seq then summaries sorted by configuration.
- Rationale: line-oriented for experiment runners, deterministic bytes, one file holds both tables.
- Alternatives: one JSON document (rejected: not streamable, spec asks for JSON lines); CSV (rejected: nested tokens).

## R4 Content-free rule
- Decision: allow-list of fields; every copied string redacted (secrets, paths) and capped at 64 characters; no hashes,
  request ids, tool names, transcripts.
- Rationale: Clarification Q1 (counts and codes only).

## R5 Song requirement of the studio family
- Decision: trailing `songOptional` flag on the command row; empty in-memory workspace when no song is given.
- Rationale: smallest shared edit; other agents' rows keep compiling; envelope already allows null revision.
- Alternatives: require a dummy `--input` (rejected: misleading for experiment runners); a separate binary (rejected:
  R6-061 says one command family).

## R7 Encrypted audits
- Decision: refuse `MGAUDIT1 dpapi` files with `studio.io.audit_encrypted` (3).
- Rationale: DPAPI lives in the Qt layer (src/qt/auditstore.cpp) and decrypting is a per-user act; the Qt-free host
  must not do it.
