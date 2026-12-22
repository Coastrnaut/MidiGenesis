# Research: context section routes (MG-3852)

## R1 Which CLI command carries the flags
- Decision: `studio part alternatives` (MG-1663). It is the only studio command that regenerates bars of a part through
  `edit::regenerateRegion` (via `arrange::composeAlternatives`).
- Rationale: one library call per version; reports already come from `RegenReport`.
- Alternatives: a new `studio regen` command (rejected: a second command for the same act).

## R2 Which MCP tool carries the arguments
- Decision: `generator.apply` gains `context` and `context_section`. With either, the tool calls `edit::regenerateRegion`
  on the open project's (or base candidate's) score with the track's id, the bars of the section or range, the strategy,
  the seed and the context options, and stores the result with `WorkspaceSessions::storeCandidate` (origin
  `generator.apply`, replay = the arguments).
- Rationale: it is the agent tool that regenerates one track region as a candidate; no other tool reaches region
  regeneration. The MGL transaction has no context arm.
- Alternatives: a new tool (rejected: tool count and duplicated schema); extending `regenerate_phrase` (rejected: MGL is
  slot 6's area this wave, and the plan language would change).
- Locks: the library refuses a locked track (`regen.locked`) and keeps locked sections and notes; the tool returns that
  error with its code.

## R3 Which studio surface carries the controls
- Decision: the variant generation panel (MG-457); its offline engine is `nativeVariantGenerator(options)`.
- Rationale: it regenerates the task's bars of chosen tracks with the native engine; the context options belong there.
- Mnemonics in the panel today: A (Variants), S (Seed), K (Tracks), R (Request limit), O (Token limit), M (Time limit),
  I (Continue), C (Cancel), U (Use offline), Y (Try another seed); Alt+D and Alt+V are taken in the window. New: Alt+X for
  "Read context" and Alt+T for "Context section", as panel shortcuts named in the labels (mnemonics do not fire under the
  offscreen test platform; the other panels use shortcuts for the same reason). Neither is used by the panel.

## R4 How refusals keep their code
- CLI: `refusal()` in studio_part maps core errors to `studio.validation.part`; `regen.context_section` and
  `regen.context_required` are passed through with their own code, and `exitCodeFor` maps them to 5 (validation).
- MCP: `fail(error)` keeps the code.
- Studio: a failed variant row shows "failed: <message> (<code>)" when both are stored (the code was dropped before).

## R5 Byte identity
- New request fields default to unset; JSON output members are added only when a section is chosen; the MCP schema adds
  two optional input properties and two optional provenance properties. The tool's input schema changes (named goldens, regenerated
  by their tools: the interface index entries of generator.apply and `part alternatives`, the studio action audit and
  command catalog / CLI reference rows of `part alternatives`, the MCP tool schema snapshots that list generator.apply).
  Every other golden stays byte-identical.
