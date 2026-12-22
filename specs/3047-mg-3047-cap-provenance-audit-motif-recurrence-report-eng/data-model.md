# Data Model: MG-3047

- Place (with `recall`): existing fields plus `recall` ("exact" | "transformed"), `changes` (ordered subset of transposed, moved_in_scale, half_speed, double_speed, timing_shifted, durations_changed; empty when exact), `reference` (true for one place per group).
- Group (theme, declared_hook, figure): `recall_counts` {exact: int >= 0, transformed: int >= 0}, exact + transformed = number of places.
