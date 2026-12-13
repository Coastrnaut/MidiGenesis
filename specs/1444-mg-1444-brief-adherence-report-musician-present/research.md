# Research: Recipe descriptions state how they differ from their base preset

## R1. What counts as a difference
- Decision: added, dropped or changed roles (strategy or instrument) and the tempo range; not pitch ranges or form.
- Rationale: AC-1 names "role, strategy or range"; pitch ranges always differ (presets declare none), so they would make
  every description pass trivially; form is not one of the named kinds.
- Alternatives: any field difference (would let "intro:4" pass as a difference statement).

## R2. How a description "names" a difference
- Decision: whole-word role name, strategy id, or "<min>-<max> BPM", case-insensitive.
- Rationale: checkable without language understanding; matches how the built-in texts already speak ("the guitar
  differs", "string pad").

## R3. Built-in descriptions that fail
- Decision: add one sentence to pop_first_sketch and trap_first_sketch naming the tempo range; keep version 1.
- Rationale: no lifecycle record, decision or fixture holds their document hash (searched 2026-12-12), and
  `cli.recipes_list` pins "v1".
