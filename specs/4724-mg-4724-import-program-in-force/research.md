# Research: program reading v2 (MG-4724)

Revised after the outside judge J4724 (2026-12-25); the rulings relayed by the lead are binding (spec Clarifications).

## R1 Where the program is lost today

- Decision: read the defect from the code at b75329331c. `smfToComposition` pass 2 (src/midi/smf.cpp, the `kind == 0xC0`
  branch) sets `tr.program` only when a file track's first program change for a channel is at tick 0; others become
  `ControlType::ProgramChange` controls. A file track whose channel has neither notes nor controls is dropped
  (`if (tr.notes.empty() && tr.controls.empty()) continue;`), so a set-up track's tick-0 program vanishes; a set-up track
  with controllers too becomes a part with no notes.
- Rationale: matches research R262's causes.

## R2 Which program counts (ruled)

- Decision: the program in force at the first note: the last change at or before that tick in merged file order (tick,
  then file track, then event); at the same tick the later one in merged order wins (research ruling R2, J4724 H1).
  Refined by report-b N1: measured at the part's own first note, its own track first (R3).
- Rationale: what a synthesizer plays at the first note; handles GM resets on a set-up track and reset-then-bass on one
  track, both common in real files.
- Alternatives: the earliest change (first draft; rejected by the ruling: it reads 0 after a reset).

## R3 Which parts take a program, and from where (ruled, report-b N1-N4)

- Decision: each part with notes, not on channel 10, takes the program in force at its OWN first note: first its own file
  track (the last change on its channel at or before that tick), else every file track on its (port, channel) in merged
  order, the later one winning at equal ticks. Parts without notes keep their v1 program; a bass role inferred from it
  becomes `other` (a mark or an empty lane's name role still wins) and a nameless such part is named after its final
  role. Channel 10 keeps its v1 program.
- Rationale: cause c (reset then bass on one track) reads 33; on a shared channel each part keeps its own track's program
  (e4) and a part that starts later reads the change made before it (e10), so v2 never reads worse than v1 there; no
  second bass from a controller-only set-up part; the exported drum kit never changes.
- Alternatives: one program per channel at the channel's first note (round 2; wrong for later parts, N2); own tick-0
  program kept (round 2 FR-007b; made cause c unreachable, N1).

## R4 Ports

- Decision: key the channel program by (port, channel), the port of a file track being its first FF 21 meta event, else
  0, exactly as `sourcePort` (MG-3591).
- Rationale: the same channel on two ports is two instruments; the port is already read per file track.
- Alternatives: ignore ports (wrong for multi-port files); out of scope (rejected: cheap to do right).

## R5 How callers select the reading

- Decision: `ImportOptions::roleReading` / `OpenOptions::roleReading` gain the value; `--role-reading
  program_v1|program_v2` on `midigenesis analyze` and `midigenesis_ws import`.
- Rationale: the defect report names analysis and command-line import; other readers keep v1 (frozen results).

## R6 Warning wording (ruled)

- Decision: `program_v1` and `names_v2` keep today's exact text; only `program_v2` gets the rule-naming text, keeping
  the opening words (J4724 H4). The v2 text is owner wording.

## R7 Proof and the 183-song run (ruled)

- Decision: proof is the planted tests (each red without the fix, v1 pinned from today's build) plus research's Lakh
  recount. The 183-song run is a smoke check only: J4724 parsed all 183 files and found no program change in any of them,
  so both readings agree by construction. Roles are taken from the import's per-part roles (analysis reads roles from
  track names after the import and could hide a change). A role change on a part whose track name gives a role other
  than drums under the MG-4177 track-name rule (the names_v2 rule) is a failure; others are listed findings
  (report-b N6).
- Alternatives: a committed golden over the songs (rejected: no songs or per-title scores in the repo).
