# Research: song spec before the plan

Source: the research kit at `4dfaf356b:docs/lab/prompt-kit/03-s0-song-spec.md` and `04-s1-mgl-plan.md`, named in docs/lab/songwriter-guide.md.

## Decision 1: new prompt ids, not new versions of `plan.system`

- **Decision**: `song.spec.system/user/repair` and `plan.from_spec.system/user/repair`, each version 1.
- **Rationale**: `plan.system` asks for a plan from a brief, and its versions 1 to 5 are in use and in records. A plan from a spec is another task.

## Decision 2: limits of the spec's engines only

- **Decision**: measure the engines that the spec names, each time, with the measure of MG-636.
- **Rationale**: the full list (MG-3793) costs input tokens on every request; a spec names at most a few engines.
- **Alternatives considered**: a table in the text; it would go stale.

## Decision 3: what differs from the kit

| Kit | Here | Why |
|---|---|---|
| melody tracks are placeholders `THEME TBD_<TYPE>` | a lead plays the engine or theme of the spec | the product has no separate hook step, and a plan with an undeclared theme does not compile |
| VOICING among the forbidden statements | not forbidden | VOICING shapes chords today (MG-1518, MG-3829) |
| engine shortlist per genre | any engine that accepts the role and is not on the avoid list | the product has no shortlist |
| album motif field | left out | belongs to the album feature |

## Decision 4: validation explains, compile replaces

- **Decision**: the advice of `mgl.compile.engine_failed` gives the measured limits, as the replacement warning does; the codes stay `mgl.compile.engine_failed` (error) and `mgl.compile.engine_fallback` (warning).
- **Rationale**: both exist; what was missing is the number that the person needs.
