# Data Model: MG-3765

- **Selector**: `NAME` (whole section name, case-insensitive), `KIND[N]` (N >= 1), `KIND[last]`; at most 64 characters.
- **Resolution**: the 1-based number of the matching section. Refusal: `chart.extract.section` with
  `section selector S: <reason>; the chart's sections: 1 Intro, 2 Verse 1, ...`.
- **MCP chart.extract input**: `section` (integer) or `section_selector` (string), exactly one.
