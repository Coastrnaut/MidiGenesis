# MG-445 Timeline comparison: research notes

Round 3 research note. One new source (S623) and one registered source (S510) inform MG-445; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S623 | Gleicher, Considerations for Visualizing Comparison (2025 summary of his comparison framework) | The three comparative design categories | Comparison designs juxtapose (separate views), superpose (one shared coordinate system) or explicitly encode the relationship. | Side by side on one shared tick axis, an overlay strip in the after timeline's coordinates and an explicit difference list together show where and what changed. | Text-only diff; overlay only. | `test_timeline_compare_panel`; `core.timeline_compare` |
| S510 | Ableton, Live 12 Reference Manual, Arrangement View | 6.1 overview, 6.2 zoom/follow | Zoom and scroll navigation of the arrangement (already used by MG-436). | Both compared timelines reuse the MG-436 navigation and stay on the same zoom and scroll. | Independent navigation per view (rejected: bars drift apart). | `test_timeline_compare_panel` synchronized viewports |

Decisions without an external source:

- Differences are computed by stable track and note ids, placed in the after version's sections.
- The panel shows private read-only copies read with workspace snapshots; nothing is written.

Limitations:

- No merge or restore from the comparison (history/version features own those actions).
- The overlay strip summarises per track and section; note-level overlay inside the roll is the piano roll's comparison work.
- No user study; automated tests only.
