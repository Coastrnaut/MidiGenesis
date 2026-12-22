# Data model: MG-2797

## PlotColours (GUI value type, no persistence)

| Field | Light palette | Dark palette (base lightness < 128) |
|-------|---------------|--------------------------------------|
| dark | false | true |
| background | palette base (white for light/default) | palette base |
| frame | #A0A0A0 (today) | palette mid (border token) |
| heat(v) | `SimilarityHeatmapModel::heatColor(v)` (today) | base + (ink #96C8FF - base) * clamp(v, 0, 1), per channel, rounded |
| tension | #C81E1E (today) | #FF7878 |
| energy | #14963C (today) | #6EDC8C |

Validation: v outside 0..1 is clamped; tension and energy contrast against background >= 3:1 on the shipped dark themes.
