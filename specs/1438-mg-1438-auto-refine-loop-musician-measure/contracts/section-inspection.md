# Contract: energy section inspection (MG-1438)

`Result<SectionInspection> arrange::inspectEnergySection(const EnergyCurve& curve, std::size_t section)`; error
`energy.bad_section`. `SectionInspection::text()`:

```text
chorus (section 2, bars 5-8): target 0.80
mean 0.55 over 3 of 4 bars with material (bars without material are left out of the mean)
bar 5: 0.50
bar 6: 1.00
bar 7: no material
bar 8: 0.15 (sections overlap)
scale: values are fractions of bar 6, the busiest bar of the song (raw 2.00 = onsets per quarter note x mean velocity / 127)
```

With no material in the section: `mean: not measured (0 of 4 bars with material)`. With no material in the song:
`scale: undefined (the song has no material)`. Studio panel: QLabel `energySectionInspection` shows `text()` of the
selected section; `EnergyCurvePanel::inspectionText()` returns it.
