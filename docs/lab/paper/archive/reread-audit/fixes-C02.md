# RP-176 fixes for C02

Source audit: docs/lab/paper/archive/reread-audit/reread-C02.json (pin 541a5aa6). lit/C02.json was unchanged since the pin, so every
record fix was applied as written. Fixes are logged in C02.json `wording_log`.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C02-R1 | arxiv:2405.09901 | music_domain | applied | (missing) -> true (defect 1) |
| 2 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | music_domain | applied | (missing) -> true (defect 1) |
| 3 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | manuscript (line 932) | applied (to lead) | manuscript not edited; listed below (defect 2) |
| 4 | C02-R1 | doi:10.1109/icassp43922.2022.9747802 | manuscript (line 933) | applied (to lead) | manuscript not edited; listed below (defect 3) |
| 5 | C02-R1 | doi:10.1109/icassp49357.2023.10095098 | music_domain | applied | (missing) -> true (defect 1) |
| 6 | C02-R2 | doi:10.1109/tmm.2022.3161851 | music_domain | applied | (missing) -> true (defect 1) |
| 7 | C02-R2 | doi:10.1109/taffc.2017.2737984 | music_domain | applied | (missing) -> true (defect 1) |
| 8 | C02-R2 | doi:10.1007/978-3-031-90167-6_1 | music_domain | applied | (missing) -> true (defect 1) |
| 9 | C02-R3 | arxiv:2010.07518 | music_domain | applied | (missing) -> true (defect 1) |
| 10 | C02-R3 | arxiv:2010.07518 | finding | applied | checked against cached PDF Sec 5: the one-tailed unpaired t-tests (P < .0001) are stated for the Fig. 6 chord distributions only; Fig. 7 melody pitches have no test (defect 2) |
| 11 | C02-R3 | arxiv:2209.00182 | manuscript (line 937) | applied (to lead) | manuscript not edited; listed below (defect 1) |

Not an audit defect (brief rule 5): reasons[C02-R2] arxiv:2208.14345 (MeloForm, a melody generation study) had no
music_domain field and the audit (which did not re-read this link) said nothing; set true and logged.

Manuscript[] verdicts `false_match` (line 770, ComposerX reference entry matched on co-author names Yi Wang / Yipeng
Huang for arxiv:2405.09901 and arxiv:2310.01798): no fix; the matcher hit a different work, the entry is correct.

## Needs round-14 review
None (no defect has changes_counted true).

## Manuscript fixes for the lead
- line 932: current 'In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song form layer is associated with better whole-song structure than flat generation; form labels alone, given to a flat generator, did not produce it (Wang et al. 2024; Zou et al. 2022).' -> fix 'In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song structure layer (a form or a bar-relation graph) is associated with better whole-song structure than flat generation (Wang et al. 2024; Zou et al. 2022); form labels alone, given to a flat generator, did not produce it (Wang et al. 2024).' (doi:10.1109/icassp43922.2022.9747802; audit defect 2)
- line 933: current 'The support is not uniform: in Zou et al. (2022), a generator conditioned on an explicit structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure, so an explicit structure layer is not sufficient by itself.' -> fix 'The support is not uniform: in Zou et al. (2022), a generator conditioned on its own generated structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure (2.31 against 2.41; no test reported) and slightly above it with a real-song graph (2.54), so an explicit structure layer is not shown to be sufficient by itself.' (doi:10.1109/icassp43922.2022.9747802; audit defect 3)
- line 937: current 'In real pop songs, phrase and section boundaries are marked by cadential harmony and long notes (S. Dai et al. 2020; S. Dai et al. 2022).' -> fix 'In real pop songs, phrase and section boundaries are marked by cadential harmony and long notes (S. Dai et al. 2020), and the melodic tonic is more frequent at phrase ends than elsewhere (S. Dai et al. 2022).' (arxiv:2209.00182; audit defect 1)
