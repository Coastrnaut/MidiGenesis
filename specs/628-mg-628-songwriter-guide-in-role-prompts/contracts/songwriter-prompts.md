# Contract: songwriter prompts in the catalogue (MG-628)

Extends specs/625-mg-625-prompt-kit-in-the-product/contracts/prompt-kit.md. The MG-625 catalogue stays the only prompt
store.

## Entries

See [data-model.md](../data-model.md) for the ten new entries. Rules:

1. No existing (id, version) text changes. All 19 MG-625 pins and `mgl::kModelReferenceSha256` stay as they were.
2. Every new entry is pinned in `tests/core_standalone/prompt_kit_check.cpp`; the composed planner prompts (v1, v2, v3)
   and the historical role prompt rendering are pinned in `tests/core_standalone/songwriter_guide_check.cpp`.
3. A later text change adds a new version; it never edits a pinned text. Each new or changed hash is recorded in
   `.autonomy/evidence/MG-628/README.md` (later features: their own evidence) with the old value.

## Composition

- `composedPlanSystemPrompt(v)`: v1 and v2 = `plan.system vN` + `\n\n` + `mgl::modelReference()`; v3 = `plan.system v3`
  + `\n\n` + `songwriter.guide v1` + `\n\n` + `mgl::modelReference()` + `\n\n` + `mgl.reference.songwriting v1`; any
  other value = v2.
- The planner (`llmPlanRequest`) uses it; `PlanPromptOptions::version` 3 selects v3 with `plan.repair v2` and the kit
  checks of v2; default stays 2.
- `roleCommentarySystem(title, role)`: `role.commentary.system v2` (ROLE_TITLE, ROLE_GUIDE = excerpt) for the five
  roles in `songwriterGuideRoles()`; v1 (ROLE_TITLE) otherwise or when rendering fails.
- `detail::providerCommentary(..., guideRole)`: the AI song flow specialist stage passes the specialist role; the
  standalone specialist entry points and review roles pass nothing (v1, byte-identical to before).

## Budgets

- Composed v3 <= 12,000 bytes. Each excerpt <= 700 bytes.

## Prohibited content

- URLs, user paths, key-shaped text, artist names, imitation wording ("in the style of", "sounds like"), copied music.
