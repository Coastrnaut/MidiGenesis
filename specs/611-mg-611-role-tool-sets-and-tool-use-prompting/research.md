# Research: Role tool sets and tool-use prompting

Sources are the project's own records and code; no new external sources (the strict-tool facts were verified for
MG-174/MG-361: S580..S586 in docs/research/source-register.md).

## R1 Where roles consult providers in the app
- Decision: wire the tool loop into `orch::askProvider`, reached by every coordinator role (lead composer, analysts,
  theorist, transition, critic) via `RoleContext`.
- Rationale: one choke point; the composer session (and the AI song flow through it) runs the coordinator.
- Alternatives: per-role rewrites (duplicated); the MG-374 full-song workflow (not used by the app).

## R2 What a proposal is in a composer session
- Decision: MGL transaction or revised MGL plan (`ChangeRequest` Transaction / PlanRevision).
- Rationale: the coordinator's review merge dry-runs, lock-checks and stages exactly these; nothing else reaches the
  person's approval in the Session tab. MGL ops: replace_motif, revise_chord, regenerate_phrase, adjust_track.
- Alternatives: whole-score JSON (MCP song.propose) - cannot become a session proposal; literal note lists - no MGL op.

## R3 Read tools for a coordinator role
- Decision: Qt-free song tools over the immutable session snapshot (thread-safe; the coordinator runs off the GUI
  thread). Registry score.* / evaluate.* address MCP file-workspace sessions and are inadmissible (MG-361).
- The MG-375 harness tools (score_summary, score_sections, score_notes, score_harmony, score_motifs, window_check_draft)
  are the model: same meanings, now in the core.

## R4 Generation material tools
- Decision: registry analyze tools (melody.*, harmony.*, rhythm.*, generator.*, arrangement.*), injected into the core
  by a resolver built in mg_mcp (strict projection, empty ToolContext). Their output is material only.

## R5 Budget, consent, audit per turn
- Decision: each loop turn is a normal `provider.send` through the session's provider chain (consent gate, budget
  ledger, audit, redaction in the GUI chain). A local budget guard refuses unsent once calls, output tokens or time are
  spent. MG-174 loop limits: ≤ 8 tool calls per turn, 2 invalid inputs.

## R6 Durability
- Decision: `runDurableToolLoop` when the AI flow's adopted session has a task with the role; loop id
  `coord-<role>-<n>`. Otherwise in memory, labelled "not durable" in the run log. No invented session records.

## R7 Prompt guidance
- Decision: one compact paragraph per kind naming the offered tools; generation/planning: inspect, draft, check,
  propose, answer; analysis: inspect, measure, check answer. Ported MG-375 wording ("check your draft with ... and fix
  every issue it reports before you answer"). Must pass `promptMinimizationViolation`.

## R8 Default on
- Decision: session checkbox default on; Roles panel per-role switch (stored config with a provider profile and tools
  off disables tools for that role). `defaultRoleConfiguration` stays offline/tools off (validation requires a
  provider for tools).
