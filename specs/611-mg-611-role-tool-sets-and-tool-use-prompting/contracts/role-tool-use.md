# Contract: role tool use (MG-611)

## Song tools (session binding: the coordinator snapshot; workspace binding: the main head)
All schemas strict: every property required, `additionalProperties: false`. Results are JSON text.

| Name (provider name) | Class | Input | Result |
|---|---|---|---|
| song.summary (song_summary) | read | {} | key, tempo, meter, ppq, bars, per-track name/role/program/notes/range/locked, section count |
| song.sections (song_sections) | read | {} | label, type, start_bar (1-based), bars, energy, tension, locked |
| song.notes (song_notes) | read | {track, from_bar, to_bar} | ≤ 200 notes: bar, tick_in_bar, duration, pitch, velocity, locked; truncated flag |
| song.harmony (song_harmony) | read | {from_bar, to_bar} | chords: bar, symbol, roman, pitch_classes, locked |
| song.motifs (song_motifs) | read | {} | motif ids, degrees, durations; plan themes |
| song.plan (song_plan) | read | {} | the MGL plan text (formatted) or "no plan" |
| song.metrics (song_metrics) | read | {family} | known symbolic metrics of that family (id, value, units, confidence); aesthetic_judgement false |
| song.check_draft (song_check_draft) | read | {kind: answer|transaction|plan, draft, family} | accepted, issues (≤ 20), footprint/diff counts, metric family with/without the change |
| song.propose_change (song_propose_change) | propose | {kind: transaction|plan, change, reason} | staged: true + id + footprint, or an error result |

- `transaction` = an MGL patch JSON object (`{"mgl_patch":1,"ops":[...]}`, base revision filled in by the tool);
  `plan` = a complete MGL plan text. Both are checked by the review merge's dry run (MGL validity, effect, locks).
- `answer` = the role's final JSON answer, checked against the role's answer schema.
- The propose tool never changes the song; the session stages accepted proposals for the person's approval.

## askProvider
`ProviderAnswer askProvider(ModelProvider&, StructuredRequest, const ProviderBudget&, Provenance&, RoleToolSession* = nullptr)`
- Tool path iff `tools != nullptr`, provider `capabilities().toolUse`, `budget.maxCalls - prov.calls >= 2`, the role
  has session tools. Max iterations = min(policy turns, remaining calls). Refusals before sending as today.
- Failures: `tool loop failed: <code>` (provider, budget `budget.calls|budget.tokens|budget.time`, tool.*) → caller
  falls back offline with the reason.

## Coordinator
`SessionConfig::tools` (`std::shared_ptr<const RoleToolPolicy>`; null = no tools). Tool proposals: author = role,
summary `tool proposal: <reason>`, merged in the role's stage.

## Errors
`orch.songtool.input`, `orch.songtool.track`, `orch.songtool.range`, `orch.songtool.change`, `orch.songtool.locked`,
`orch.songtool.no_plan`, `orch.songtool.answer` - returned as tool error results, never thrown.
