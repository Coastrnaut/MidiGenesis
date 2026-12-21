# Contract: section fill

## Core (`midigenesis/arrange/section_fill.h`)

```cpp
std::vector<StableId> drumParts(const Composition& song);                    // drums or percussion role, song order
StableId defaultDrumPart(const Composition& song);                           // first unlocked, else first, else 0
Result<SectionFillPreview> previewSectionFill(const Composition& song, const SectionFillRequest& r);  // song unchanged
Status commitSectionFill(Composition& song, const SectionFillPreview& p);    // fill.stale_preview when it changed
```

Errors: `fill.section`, `fill.no_bar_before`, `fill.no_drum_part`, `fill.not_drums`, `fill.unchanged`,
`fill.stale_preview`, `regen.locked` and the errors of the scoped regeneration. A refusal changes nothing.

## Window (section inspector)

| Object name | Accessible name | State |
|---|---|---|
| `sectionEditFillPart` | Drum part for the fill | on with sections and a drum part |
| `sectionEditFillVariation` | Fill variation number | on with sections and a drum part |
| `sectionEditFillPreview` | Preview a drum fill before the section | on with sections and a drum part |
| `sectionEditFillKeep` | Keep the previewed drum fill | on only with a current fill preview |
| `sectionEditFillDiscard` | Discard the previewed drum fill | on only with a current fill preview |

`SectionEditPanel::fillPreviewChanged()` is emitted whenever a fill preview appears or goes; `fillPreview()` returns the
current one or null. The shell answers it by setting or clearing the piano roll's proposal preview.
