# Contract: rhythm.accent_alignment_v2 (MG-2074)

Registry: family `versioned`, version 2, category Rhythm, kind descriptor, target 0.5..0.8 (as the old id), appended
after `harmony.chromaticism_weighted`. Formula names the grouping rule and the metadata key `analysis.grouping`. Source
"original implementation; versioned fix of rhythm.accent_alignment (MG-2074, research ruling g019)".
Explanation: "strong minus weak velocity D (grouping G1[; G2...])".
Relation row: copy of `rhythm.accent_alignment`'s row.
Metadata `analysis.grouping`: optional, "<int>+<int>[+<int>...]", positive integers; read only by this id.
Unchanged: `rhythm.accent_alignment` and every CHART, lock and weight-profile reader of it.
