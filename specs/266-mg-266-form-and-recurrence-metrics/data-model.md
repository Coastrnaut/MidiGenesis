# Data model: MG-266

Family `form`, category longform, version 1, kind descriptor.

Analysed bars: 0..B-1, B = min(256, bar of the last pitched onset + 1). Bar material M_b = set of (slot,
rel) over pitched notes (role not drums/percussion, duration > 0) starting in bar b: slot = floor((start -
barStart) / (ppq / 4) + 0.5), rel = pitch - lowest pitch starting in bar b. Similarity S(i, j) =
|M_i ∩ M_j| / |M_i ∪ M_j|, 0 if either is empty. Non-empty bars E.

| id | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|
| form.self_similarity_mean | mean S over pairs i < j in E | similarity 0..1 | raw | abs(E) < 2 | shared-input: longform.repetition_balance | min(1, abs(E)/32) |
| form.repeated_block_coverage | bars of E inside a repeated block / abs(E); block: diagonal run of S = 1 of length R at lag k with min(R, k) >= 2, covering i..i+R-1 and i+k..i+k+R-1 | share | raw | abs(E) < 2 | shared-input: interval.longest_repeat | min(1, abs(E)/32) |
| form.section_contrast | mean over consecutive sections (sorted by start bar, each with non-empty analysed bars) of 1 - mean S over their non-empty bar pairs | dissimilarity 0..1 | raw | < 2 such sections | shared-input: arrangement.section_contrast | min(1, pairs/6) |
| form.motif_recurrence | bars of E with S >= 0.75 to another bar / abs(E) | share | raw | abs(E) < 2 | shared-input: melody.motif_recurrence | min(1, abs(E)/32) |
| form.boundary_novelty | mean N(s) over distinct section starts s with 2 <= s <= B-2; N(i) = (S(i-2,i-1) + S(i,i+1))/2 - (S(i-2,i) + S(i-2,i+1) + S(i-1,i) + S(i-1,i+1))/4 | -1..1 | (raw+1)/2 | no such boundary | independent | min(1, boundaries/6) |
| form.phrase_length_entropy | H (bits) of phrase lengths in quarter notes (floor(x+0.5)); phrases on the melody line split where onset - max end so far >= ticksPerBeat(bar of onset) | bits | raw/3 | < 2 phrases | shared-input: melody.phrase_development | min(1, phrases/16) |

APIs: `formSelfSimilarityMatrix(c)` (B x B, row-major vector of rows), `formNoveltyCurve(c)` (bar i, N(i))
for 2 <= i <= B-2, `phraseLengths(c)` (quarter notes, unrounded, in order).
