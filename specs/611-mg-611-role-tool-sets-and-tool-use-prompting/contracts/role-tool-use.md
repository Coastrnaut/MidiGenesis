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

## Privacy of tool traffic (privacy fix 2026-12-03; FR-008 redaction under the MG-179 policy)
`include/midigenesis/ai/privacy.h` (mg_core). `StructuredRequest::songTracks` (name, alias "<role> <n>"; never sent)
is set by `ai::SongScopedProvider`, which the coordinator puts around the provider of every role step (and the
critique iteration and the full-song windows put around theirs). `sanitizeRequest` (the chain's
`PrivacyFilteredProvider`) replaces withheld names by aliases in the system prompt, turn text, tool inputs and tool
results (JSON string values only, keys and structure kept), then redacts and caps tool results like turn text; the
reply's text and tool inputs get the real names back. With `PrivacyPolicy::shareTrackNames` the names are sent after
redaction and nothing is restored. `RedactionReport::trackNames` counts replacements. The MCP stdio tools and the
workspace-binding role tools are unchanged: their results are filtered where they are sent to a provider.

## Errors
`orch.songtool.input`, `orch.songtool.track`, `orch.songtool.range`, `orch.songtool.change`, `orch.songtool.locked`,
`orch.songtool.no_plan`, `orch.songtool.answer` - returned as tool error results, never thrown.

## Resumable loops (follow-up 2026-12-02)
`include/midigenesis/orchestration/durable_role_loops.h` (mg_core, no Qt, no network).
- `durableRoleLoopRunner(DurableRoleLoopConfig)` is the `RoleToolPolicy::runner` of a durable composer run. Loop id
  `<run>-<role>-<attempt>` (run id 1..16 of `[a-z0-9]`, kept with the run; attempt = the role's loop count in the
  run), recorded through `ws::runDurableToolLoop` on the task returned by `taskFor` (default `sessionRoleTask`); no
  store or no task: in memory, as before.
- Running the same run again (the person's Resume, never automatic) replays saved answers and tool results; the
  propose tool is recomputed (`DurableLoopOptions::recompute`) so its proposal is staged once in the resumed run; the
  loop continues at the first turn without a saved answer. A turn with an unknown outcome is not sent:
  `toolloop.decision_needed` until `ws::resolveUnknownTurn` (person only; billable retry needs the acknowledgement).
- Budget: `DurableLoopOptions::maxSends = loop iterations`, counting every recorded send of every run; a spent budget
  refuses the next turn before sending (`budget.calls`, unsent, loop stays resumable). `askProvider` counts replayed
  turns (and their reported usage) against the session's call and token budgets.
- A changed request under a stable id (`ws.toolloop.changed`) starts generation `-g<k>` (k <= 4) fresh, unless the old
  loop waits for a decision (`toolloop.decision_needed`, nothing sent). `openRunLoops(store, run)` lists the run's
  unfinished loops, superseded generations excluded.
- Studio: `ComposerSessionService` keeps the draft `composer.resume` (`mg.composer.resume/1`: run, session, plan text,
  start parameters, base token, state running|interrupted|done; no provider, consent or credential data), offers
  `resumeInfo()` / `resumeRun()` and the Session tab button `sessionResumeRun` ("Resume interrupted run"); lost-answer
  turns are decided first through the loop decision prompter (Retry may charge again / Abandon / Cancel). Resume is
  refused when the song changed since the run started.
