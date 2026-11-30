# Data model: MG-268

Family `expressive`, category expression, version 1, kind descriptor. Notes: duration > 0. Pitched = role
not drums/percussion. Constant-velocity rule: if all velocities a metric considers are equal, the metric is
unknown ("constant velocity: no dynamics recorded").

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| expressive.velocity_contour_correlation | Pearson(pitch, velocity) over melody-line notes | -1..1 | (r+1)/2 | < 3 notes, constant velocity, constant pitch | shared-input: expression.velocity_arc | min(1, notes/64) |
| expressive.dynamic_range | max - min over bars (bar index of the onset) of mean velocity of pitched notes starting there | velocity steps | /127 | < 2 bars with pitched notes, constant velocity | shared-input: expression.velocity_range | min(1, bars/16) |
| expressive.articulation_ratio | mean over pitched notes with a later distinct onset in their track of min(1, duration / (next onset - start)) | gate ratio 0..1 | raw | no such note | shared-input: expression.articulation_variety | min(1, ratios/64) |
| expressive.tempo_deviation | E = end of last note; mean = sum(bpm_k x len_k)/E over tempo segments clipped to [0, E); raw = sum(abs(bpm_k - mean) x len_k) / E / mean | relative deviation | min(1, raw/0.2) | no note | independent | 1.0 (tempo map is complete) |
| expressive.phrase_end_lengthening | mean over melody phrases (MG-266 rule) with >= 3 notes of last duration / mean duration of the others | ratio | min(1, raw/4) | no such phrase | shared-input: form.phrase_length_entropy | min(1, phrases/16) |
| expressive.accent_consistency | positions = (num, den, slot) on the MG-263 grid; over notes of all tracks at positions with >= 2 notes: 1 - SS_within / SS_total of velocity | share | raw | no repeated position, or constant velocity among them | shared-input: rhythm.metric_accent_alignment | min(1, notes/64) |
