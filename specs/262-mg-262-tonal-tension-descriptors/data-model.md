# Data model: MG-262

`TensionWindow { int bar; Tick start; Tick end; double soundingTicks; double cx, cy; double dispersion; double keyDistance; double tension; }`
— one per bar with sounding pitched material (soundingTicks > 0), in bar order. Bars run from 0 while
barToTick(bar) < last pitched note end.

Family `tension`, category harmony, version 1, kind descriptor.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| tension.pc_dispersion | mean dispersion over windows | 1 - resultant length (0..1) | raw | no window | shared-input: pitch.class_entropy_weighted | min(1, windows/32) |
| tension.centroid_motion | mean centroid distance between consecutive windows | circle-of-fifths distance per bar change (0..2) | raw/2 | < 2 windows | independent | min(1, (windows-1)/32) |
| tension.key_distance | mean distance centroid -> local tonic-triad centroid | circle-of-fifths distance (0..2) | raw/2 | no window | shared-input: harmony.scale_alignment | min(1, windows/32) |
| tension.curve_correlation | Pearson(section planned tension, mean section proxy) | correlation -1..1 | (raw+1)/2 | < 3 sections with windows, or zero variance either side | shared-input: longform.tension_resolution, longform.energy_arc_fit | min(1, sections/6) |
| tension.resolution_lag | mean bars from section peak to first window at/below midpoint(peak, section min), censored at section end | bars | min(1, raw/8) | no section with >= 2 windows and a non-flat curve | shared-input: longform.tension_resolution | min(1, sections/6) |

Flat: peak - min <= 1e-12. Threshold comparison uses tolerance 1e-12.
Minor-type scales (minor third in the tonic triad): minor, aeolian, harmonic_minor, melodic_minor, dorian, phrygian, locrian.
