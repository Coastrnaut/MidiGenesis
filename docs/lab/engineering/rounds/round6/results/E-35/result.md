# Result E35 (registered run)

- Entry sha256: `225a94499683dca92aae9d8d1c2e09d3b096a2212c4a0496570b903d09aa6d54`
- Evidence weight: by_construction; claim family: -; moves: -
- Support predicate: check passes when false accepts == 0, crashes == 0 and no extra field is silently dropped (by_construction; never moves a claim)
- Outcome: not estimable
- Reason: incomplete census: 1 audited tool(s) not fuzzed on the paths they are exposed on

The data the primary needs do not exist; no estimate was computed and no effect size is implied.

Coverage:

| exposed | in_app | mcp | status | tool |
|---|---|---|---|---|
| ['mcp'] | False | True | fuzzed | arrangement.apply |
| ['mcp'] | False | True | fuzzed | arrangement.density |
| ['mcp'] | False | True | fuzzed | arrangement.orchestrate |
| ['mcp'] | False | True | fuzzed | arrangement.roles |
| ['mcp', 'in_app'] | True | True | fuzzed | arrangement.sections |
| ['mcp', 'in_app'] | True | True | fuzzed | arrangement.templates |
| ['mcp', 'in_app'] | True | True | fuzzed | arrangement.transition |
| ['mcp'] | False | True | fuzzed | candidate.create |
| ['mcp'] | False | True | fuzzed | candidate.discard |
| ['mcp'] | False | True | fuzzed | candidate.list |
| ['mcp'] | False | True | fuzzed | edit.apply |
| ['mcp'] | False | True | fuzzed | edit.compare |
| ['mcp'] | False | True | fuzzed | edit.preview |
| ['mcp'] | False | True | fuzzed | edit.undo |
| ['mcp', 'in_app'] | True | True | fuzzed | engines.search |
| ['mcp'] | False | True | fuzzed | evaluate.adherence |
| ['mcp'] | False | True | fuzzed | evaluate.compare |
| ['mcp'] | False | True | fuzzed | evaluate.critique_support |
| ['mcp'] | False | True | fuzzed | evaluate.diagnose |
| ['mcp'] | False | True | fuzzed | evaluate.gate |
| ['mcp'] | False | True | fuzzed | evaluate.metrics |
| ['mcp'] | False | True | fuzzed | evaluate.uncertainty |
| ['mcp'] | False | True | fuzzed | evolve.mutate |
| ['mcp'] | False | True | fuzzed | evolve.operators |
| ['mcp'] | False | True | fuzzed | evolve.rank |
| ['mcp'] | False | True | fuzzed | evolve.recombine |
| ['mcp'] | False | True | fuzzed | evolve.refine |
| ['mcp'] | False | True | fuzzed | evolve.refine_keep |
| ['mcp'] | False | True | fuzzed | evolve.search |
| ['mcp'] | False | True | fuzzed | export.audio_preview |
| ['mcp'] | False | True | fuzzed | export.midi |
| ['mcp'] | False | True | fuzzed | export.musicxml |
| ['mcp'] | False | True | fuzzed | generator.apply |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.arpeggio |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.bass |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.chords |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.describe |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.drums |
| ['mcp', 'in_app'] | True | True | fuzzed | generator.melody |
| ['mcp'] | False | True | fuzzed | generator.run |
| ['mcp', 'in_app'] | True | True | fuzzed | guide.read |
| ['mcp'] | False | True | fuzzed | harmony.apply |
| ['mcp', 'in_app'] | True | True | fuzzed | harmony.cadence |
| ['mcp', 'in_app'] | True | True | fuzzed | harmony.modulation |
| ['mcp', 'in_app'] | True | True | fuzzed | harmony.progression |
| ['mcp', 'in_app'] | True | True | fuzzed | harmony.substitute |
| ['mcp', 'in_app'] | True | True | fuzzed | harmony.voicing |
| ['mcp'] | False | True | fuzzed | melody.apply_motif |
| ['mcp', 'in_app'] | True | True | fuzzed | melody.constrained |
| ['mcp', 'in_app'] | True | True | fuzzed | melody.counterpoint |
| ['mcp', 'in_app'] | True | True | fuzzed | melody.motif |
| ['mcp', 'in_app'] | True | True | fuzzed | melody.phrase |
| ['mcp', 'in_app'] | True | True | fuzzed | melody.vary |
| ['mcp', 'in_app'] | True | True | fuzzed | metrics.catalog |
| ['mcp'] | False | True | fuzzed | metrics.styles |
| ['mcp'] | False | True | fuzzed | mgl.compile_candidate |
| ['mcp', 'in_app'] | True | True | fuzzed | mgl.format |
| ['mcp'] | False | True | fuzzed | mgl.grammar |
| ['mcp'] | False | True | fuzzed | mgl.lint |
| ['mcp'] | False | True | fuzzed | mgl.registers |
| ['mcp', 'in_app'] | True | True | fuzzed | mgl.validate |
| ['mcp'] | False | True | fuzzed | permissions.status |
| ['mcp'] | False | True | fuzzed | plan.replay |
| ['mcp', 'in_app'] | True | True | fuzzed | rhythm.accent |
| ['mcp'] | False | True | fuzzed | rhythm.apply |
| ['mcp', 'in_app'] | True | True | fuzzed | rhythm.drums |
| ['mcp', 'in_app'] | True | True | fuzzed | rhythm.fill |
| ['mcp', 'in_app'] | True | True | fuzzed | rhythm.groove |
| ['mcp', 'in_app'] | True | True | fuzzed | rhythm.polyrhythm |
| ['mcp'] | False | True | fuzzed | score.harmony |
| ['mcp'] | False | True | fuzzed | score.motifs |
| ['mcp'] | False | True | fuzzed | score.notes |
| ['mcp'] | False | True | fuzzed | score.screen |
| ['mcp'] | False | True | fuzzed | score.sections |
| ['mcp'] | False | True | fuzzed | score.summary |
| ['in_app'] | True | False | fuzzed | song.check_draft |
| ['mcp'] | False | True | fuzzed | song.compose_draft |
| ['mcp'] | False | True | fuzzed | song.export |
| ['in_app'] | True | False | fuzzed | song.harmony |
| ['mcp', 'in_app'] | True | True | fuzzed | song.history |
| ['mcp'] | False | True | fuzzed | song.info |
| ['mcp'] | False | True | fuzzed | song.merge |
| ['in_app'] | True | False | fuzzed | song.metrics |
| ['in_app'] | True | False | fuzzed | song.motifs |
| ['in_app'] | True | False | fuzzed | song.notes |
| ['in_app'] | True | False | fuzzed | song.plan |
| ['mcp'] | False | True | fuzzed | song.promote |
| ['mcp', 'in_app'] | True | True | fuzzed | song.propose |
| ['in_app'] | False | False | missing_in_app | song.propose_change |
| ['mcp', 'in_app'] | True | True | fuzzed | song.read |
| ['in_app'] | True | False | fuzzed | song.sections |
| ['in_app'] | True | False | fuzzed | song.summary |
| ['mcp'] | False | True | fuzzed | workspace.close_session |
| ['mcp'] | False | True | fuzzed | workspace.list_projects |
| ['mcp'] | False | True | fuzzed | workspace.open_project |
| ['mcp'] | False | True | fuzzed | workspace.open_session |
| ['mcp'] | False | True | fuzzed | workspace.quota |

Exclusions: 0 (attempts.jsonl). Deviations: deviations.md.
