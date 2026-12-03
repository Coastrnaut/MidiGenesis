# Data model: Songwriter guide in role prompts (MG-628)

No persisted data. All entities are in-memory catalogue entries (MG-625 `PromptEntry`: id, version, purpose,
labSource, text, hash()).

## New catalogue entries

| id | version | source | placeholders | purpose |
|---|---|---|---|---|
| songwriter.guide | 1 | docs/lab/songwriter-guide.md | none | role-agnostic songwriter guide (form, harmony, melody, arrangement, avoid list, guards) |
| mgl.reference.songwriting | 1 | docs/lab/songwriter-guide.md | none | model-reference additions: theme length, register layout, avoid list |
| songwriter.role.form_specialist | 1 | docs/lab/songwriter-guide.md | none | form part excerpt |
| songwriter.role.melody_specialist | 1 | docs/lab/songwriter-guide.md | none | melody part excerpt |
| songwriter.role.bass_specialist | 1 | docs/lab/songwriter-guide.md | none | bass part excerpt |
| songwriter.role.rhythm_specialist | 1 | docs/lab/songwriter-guide.md | none | rhythm part excerpt |
| songwriter.role.orchestrator | 1 | docs/lab/songwriter-guide.md | none | orchestration part excerpt |
| role.commentary.system | 1 | MG-206 (historical inline text) | ROLE_TITLE | short commentary role prompt |
| role.commentary.system | 2 | docs/lab/songwriter-guide.md | ROLE_TITLE, ROLE_GUIDE | commentary prompt with the part excerpt |
| plan.system | 3 | docs/lab/songwriter-guide.md | none | v2 plan rules plus rule 10 pointing at the guide |

## Validation rules

- (id, version) unique; every entry pinned; pre-existing pins unchanged.
- Excerpts <= 700 bytes; composed v3 <= 12,000 bytes.
- `songwriter.guide` and `mgl.reference.songwriting` contain every `planAvoidEngines()` name and every
  `planUnrealisedConstructs()` construct.
- Rendered role prompts contain no `{{`.

## Composition (state-free)

- `composedPlanSystemPrompt(1|2)` = plan.system vN + "\n\n" + mgl::modelReference()  (unchanged)
- `composedPlanSystemPrompt(3)` = plan.system v3 + "\n\n" + songwriter.guide v1 + "\n\n" + mgl::modelReference() +
  "\n\n" + mgl.reference.songwriting v1
- `roleCommentarySystem(title, role)` = role.commentary.system v2 with ROLE_TITLE, ROLE_GUIDE = excerpt text, when the
  role has an excerpt; else v1 with ROLE_TITLE.
