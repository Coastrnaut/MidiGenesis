# Data model: MG-1873

- Input: brief `{scoped: {base_plan, lock_tracks[], scope: {from_bar, to_bar, tracks[]}}}` or the bare scoped object.
- Output `mg.kit.base_check/1`: `schema`, `seed` (0), `feasible` (bool), `codes` (list of strings in check order).
