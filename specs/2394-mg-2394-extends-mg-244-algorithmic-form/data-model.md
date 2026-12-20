# Data model: MG-2394

`arrange::KeptFeatures` (member `kept` of `TemplateAdaptation`):

| Field | Type | Rule |
|---|---|---|
| preset | string | song metadata `preset`; "none" when absent or empty |
| key | string | sharp tonic name + " " + scale name, key at bar 1 |
| tempoBpm | int | nearest whole BPM of the tempo at tick 0 |
| meterNumerator, meterDenominator | int | metre of bar 1 |
| tracks | int | number of tracks of the song (each keeps its instrument) |

Invariant: the alternative's metadata `preset` (or its absence) equals the song's.
