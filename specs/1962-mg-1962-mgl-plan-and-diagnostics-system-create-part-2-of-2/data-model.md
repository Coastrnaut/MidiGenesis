# Data Model: MG-1962

No stored data changes. Values used by the rule:

- **bar**: the theme's bar length in whole notes (its own METER, else the metre where it is first played).
- **total**: the sum of the theme's note and rest lengths.
- **upbeat**: the sum of the first upbeatItems lengths (0 without a theme PICKUP).
- **body** = total - upbeat.
- Finding rule: none when body/bar or total/bar is an integer; otherwise one `lint.theme.bar_sum` warning.
