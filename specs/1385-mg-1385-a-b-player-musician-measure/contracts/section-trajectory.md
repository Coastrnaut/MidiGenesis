# Contract: section trajectories

| Function | Result |
| --- | --- |
| cut a section out of a song | a song with that section only, starting at bar 1 |
| measure a song's sections (song, metrics) | one entry per section and metric |
| trajectories (workspace, finished comparison, metrics) | sections of all columns, one line per metric and column |

Reasons for "unmeasured": "no notes in this section", "this version has no such section", or the metric's own explanation.
Errors: `orch.compare.metric` (not a registered note metric); loading errors unchanged.

Table: columns "Metric", "Version", then one per section ("Chorus, bars 5-8"). Cells: "0.42 ratio" or "unmeasured (reason)".
Drawing: one line per version with its own line style and point shape, gaps at unmeasured sections, and a spoken text.

Test: `gui.compare_metrics.section_trajectory_unmeasured`.
