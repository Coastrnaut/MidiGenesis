# Data model: MG-267

Family `development`, category melody, version 1. Melody line L (baseline policy); iv[k] = pitch[k+1] -
pitch[k]; ioi[k] = start[k+1] - start[k]; n = |iv|. Cell j = (iv[4j..4j+3], ioi[4j..4j+3]) for j < floor(n/4);
M = cell 0; later cells j >= 1 (count m).

Class of a later cell c (first match): iv == M.iv and all ioi[k] / M.ioi[k] equal to one q: q == 1 repeat,
q > 1 augmentation, q < 1 diminution; iv == M.iv otherwise variation; iv == -M.iv inversion; iv ==
-reverse(M.iv) retrograde; iv == reverse(M.iv) retrograde_inversion; Levenshtein(iv, M.iv) <= 1 variation;
else other. (A zero ioi in M makes the ratio undefined: such a cell is variation.)

| id | kind | raw | units | normalized | unknown when | overlap | confidence |
|---|---|---|---|---|---|---|---|
| development.motif_edit_distance | descriptor | mean Levenshtein(c.iv, M.iv) over later cells | edits per cell (0..4) | /4 | m < 1 | shared-input: melody.phrase_development | min(1, m/16) |
| development.transformation_diversity | descriptor | distinct classes except other | classes (0..7) | /7 | m < 1 | independent | min(1, m/16) |
| development.thematic_return_timing | descriptor | mean gap between consecutive start[p] with iv[p..p+3] == M.iv | quarter notes | min(1, raw/64) | n < 4 or fewer than two occurrences | shared-input: longform.theme_recurrence | min(1, occurrences/8) |
| development.novelty_ratio | descriptor | windows w_p = iv[p..p+3], p = 1..n-4, not equal to any w_q with q < p / (n-4) | share | raw | n < 5 | shared-input: melody.motif_recurrence | min(1, windows/64) |
| development.repetition_balance | conformance | 4 r (1 - r), r = later cells with class != other / m | 0..1 | raw | m < 1 | shared-input: longform.repetition_balance | min(1, m/16) |

APIs: `developmentCellClasses(c)` (class name per later cell), `motifReturnTicks(c)` (onset ticks of all
occurrences of M, including the opening).
