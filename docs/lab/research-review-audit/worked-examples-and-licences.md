# Published worked examples for three intervals, and licence notes (RP-415, RP-791)

Date: 2026-12-23 (EST). Product code read at main c5a5429958. No product program was run.

## Result

1. **Each of the three methods now has a published example that my own calculation reproduces.** Two did not lack one: the product's
   tests already hold printed values of Newcombe for the paired difference (Table III) and for the Wilson interval (Table I). Only
   the exact Hodges-Lehmann interval had none. The line "not reached" in `tests/oracles/stats_methods/PROTOCOL.md:138` is out of date.
2. **`hodges_lehmann_ci` in the test oracle is a different method from the product's interval** (the protocol says so itself, line 95). The
   example with 15 values separates the two: exact 3.30 to 15.15, large-sample rule 3.05 to 15.50.
3. **`studio stats paired` prints a bootstrap interval beside the Hodges-Lehmann estimate.** The exact interval appears only in the
   equivalence result (`interval90`, `interval95`). A published example cannot test a bootstrap interval, so the rows below test the exact one.
4. **Every work in the register has a licence statement or a "none found" row.** 12 of 693 had "none found"; two of them now have a
   statement. The 14 works cited outside the register had no note in the licence table; 13 now have one and one is "not stated".

Scripts, the saved records and the licence table are in `C:/GIT/MidiGenesis-tmp/research-r/runs104/`, not in the repository.

## Part 1: the examples (RP-415)

Ran: `check_examples.py`, written from the definitions, without project code. Read: the product code
(`experiment_stats_proportion.cpp:66-98, 225-262`, `experiment_stats_paired.cpp:434-459`). The product itself was not run.

| Method in the product | Source and place | Input | Printed | Own result |
|---|---|---|---|---|
| Paired difference, method 10 | Newcombe 1998, p. 2641, Table III | both 20, first only 12, second only 2, neither 16; 95% | 0.0562, 0.3292 | 0.056156, 0.329207: match |
| Paired difference, method 8 | same row | same | 0.0618, 0.3242 | 0.061805, 0.324162: match |
| Method 10, second source | CAMIS page for SAS, paired proportions [1] | 20, 15, 6, 5; 95% | 0.002602, 0.369943 | 0.0026015, 0.3699431: match |
| Methods 10 and 8, second source | manual of the R package ratesci [2], "MOVER-NW" and "MOVER-W" | 1, 1, 7, 12; 95% | -0.5069, -0.0256 and -0.5017, -0.0361 | -0.506920, -0.025559 and -0.501663, -0.036053: match |
| Hodges-Lehmann, exact | Geyer, lecture notes 2003, pp. 2, 7-10 [3] | 15 values, below; 95% | 9.625; 3.30, 15.15; reached 0.9520874 | 9.625; 3.30, 15.15; 0.9520874: match |
| Hodges-Lehmann, exact | Geyer, course page, Examples 3.3 and 3.4 of Hollander and Wolfe [4] | 9 pairs, below; 95% | -0.46; -0.786, -0.010; reached 0.9609375 | same: match |
| Wilson, no continuity correction | CAMIS page for SAS, one proportion [5] | 36 of 154; 95% | 0.17390, 0.30659 | 0.173903, 0.306588: match |
| Wilson, lower limit only | NIST handbook 7.2.4.1 [6] | 26 of 200 (printed as 0.13 and 200); one-sided 95%, the lower limit at level 0.90 | 0.09577 | 0.095773: match |
| Clopper-Pearson | NIST handbook 7.2.4.1 [6] | 4 of 20; 90% | 0.071354, 0.401029 | 0.0713539, 0.4010281: **match to 5 decimals, not 6** |

- **Two faults in the NIST page.** Its upper limit is one too high in the sixth decimal, and it then rounds 0.401029 to 0.400. Use 5 decimals.
- **A slip in Newcombe's table, not in our copy.** For 1, 97, 1, 1 the page prints 0.8736 for method 10 and 0.8737 for method 8, although both
  methods are equal there by definition (own result 0.873672). I looked at the page image. This answers the open question of
  `rp-statistics-wrap.md` section 4. The file has the hash that `rp208-method10-table3-check.md` names, so its task T012 can go ahead.
- **No neighbouring method was counted as a match.** CAMIS and ratesci also print Jeffreys, Tango and continuity-corrected intervals; they are other methods.
- In both second sources for method 10 the correction sets the correlation to 0. Of the rows used here, only Newcombe's tests a partly reduced one.
- **Independence.** CAMIS refers to the ratesci package, so I count the two as one source.
- Newcombe's Table I was not opened: the site with a copy refused the request. Its four values in
  `tests/r6/runner/fixtures/published_examples.json` agree with my calculation (ran).
- No file name in the archive points to a source for these intervals. I did not search inside its files.

[1] https://psiaims.github.io/CAMIS/SAS/ci_for_paired_prop.html
[2] https://cran.r-project.org/web/packages/ratesci/vignettes/paired_contrasts.html
[3] https://www.stat.umn.edu/geyer/old03/5102/notes/rank.pdf
[4] https://www.stat.umn.edu/geyer/5601/examp/signrank.html, data in hwdata/t3-1.txt
[5] https://psiaims.github.io/CAMIS/SAS/ci_for_prop.html
[6] https://www.itl.nist.gov/div898/handbook/prc/section2/prc241.htm

### Test rows for engineering (extends MG-1914 and MG-1915)

| Function | Input | Expected | Tolerance |
|---|---|---|---|
| `hlExactInterval` | -4.7, 3.7, 22.4, 23.5, 14.4, 13.6, 8.7, 9.1, 20.2, 6.5, -7.8, 10.8, 15.6, 10.1, -6.9; level 0.95 | 3.30, 15.15; order 26 | 1e-9 |
| `walshMedian` | the same values | 9.625 | 1e-9 |
| `hlExactInterval` | second minus first visit: -0.952, 0.147, -1.022, -0.43, -0.62, -0.59, -0.49, 0.08, -0.01; level 0.95 | -0.786, -0.010; order 6 | 1e-9 |
| `pairedRiskDifferenceM10` | a 20, b 12, c 2, d 16; level 0.95 | 0.0562, 0.3292 | 0.00005 |
| `pairedRiskDifferenceM10` | a 20, b 15, c 6, d 5; level 0.95 | 0.002602, 0.369943 | 0.0000006 |
| `pairedRiskDifference` | a 1, b 1, c 7, d 12; level 0.95 | -0.5017, -0.0361 | 0.00005 |
| `wilson` | 36 of 154; level 0.95 | 0.17390, 0.30659 | 0.000005 |
| `clopperPearson` | 4 of 20; level 0.90 | 0.07135, 0.40103 | 0.000005 |

"Order" is the place of the limits, counted in from each end of the sorted pair averages. Geyer prints it for the 15 values as 25 left out on each
side. For the 9 values the page gives the rule but not the number; 6 is my own. *Acceptance test:* all rows pass, and the first row
fails when the large-sample rule is put in its place. The reached level (0.9520874 and 0.9609375) can be checked once an export prints it.
Lines 138 to 141 of the protocol then name these sources.

## Part 2: licence notes (RP-791)

Ran: `licence_records.py` (count, choice, requests; run it from the repository root), one request at a time, three seconds apart.
Publisher pages were read one at a time as well.

**Method check.** Three works with a known licence gave the same answer again: arXiv 1306.1461 and 2008.01046, and 10.1002/poi3.70041 at Crossref.

| Group | Works | Result |
|---|---|---|
| Cited outside the register | 14 | open licence 11 (CC BY 8, CC BY-NC-SA 1, CC BY-NC-ND 2); arXiv's own licence 1; publisher's own terms 1 (Newcombe); not stated 1 (Cameron and others 2008) |
| Row "none found" | 12 | 2 have a statement now (IJCAI 2023/640: copyright, no licence named; CDE: free to read, no licence named); 10 still none |
| OpenAlex label, publisher copy | 14 | 14 of 14 agree with Crossref (11) or the publisher's page (3) |
| OpenAlex label, arXiv copy | 20 | 20 of 20 agree with arXiv |

- **The last row repeats work.** RP-735 had compared these labels already, and those that differed have their own rows since, so they were not in the
  group I drew from. It says nothing new about the quality of the labels. I had asked for these before the lead's correction arrived.
- **What the 14 of 14 supports.** 11 of the 14 belong to the labelled works without an arXiv number (117 by my count, 121 in RP-735). The draw came
  from copies at doi.org only, so it does not cover the repository copies. 106 of the 117 are not compared.
- MIT Press, University of California Press, Microsoft, SourceForge and Wiley refused the request, and IEEE gave an empty page. They were left alone.
- One page contradicts itself: Fiel Peres 2026 links CC BY 4.0 but speaks of "non-commercial use".
- Two works cited outside the register (Ferraz 2024, Zhang 2025b) also have an ACL edition; only the arXiv copy was looked up.

**How it goes into the register.**

1. In `doc3-licences.tsv`, replace the "none found" rows of IJCAI 2023/640 and CDE, and add the 14 rows of the third table below. `read_on` is
   2026-12-23 for all. Tried on a copy in memory: the licence check of `build_sources.py` finds 0 problems.
2. **Do not put the 14 works of the first table there.** The check then reports 14 problems, because they are not in the register. Give each entry of
   `CITED_ONLY` the fields `licence`, `license_from` and `read_on` instead, and Newcombe the same beside its reason in `CITED_OUTSIDE_REGISTER`.

**Left:** 10 works without a statement, 106 labels to compare. The limit of 60 works is used up.

### Cited outside the register

| work_key | copy | licence | license_from | address | note |
|---|---|---|---|---|---|
| doi:10.1162/rest.90.3.414 | published copy | not stated | Crossref | https://api.crossref.org/works/10.1162%2Frest.90.3.414 | no licence field at Crossref; the publisher page refused the request (403) |
| doi:10.11613/bm.2026.010101 | published copy | CC BY 4.0 | page | https://biochemia-medica.com/en/journal/36/1/10.11613/BM.2026.010101 | the page links CC BY 4.0, but its sentence says "non-commercial use"; no licence field at Crossref |
| arxiv:2406.15885 | arXiv copy | arXiv non-exclusive distribution 1.0 | arXiv | https://arxiv.org/abs/2406.15885 | read in the licence field of the arXiv record service |
| arxiv:2310.12404 | arXiv copy | CC BY-NC-SA 4.0 | arXiv | https://arxiv.org/abs/2310.12404 | read in the licence field of the arXiv record service |
| arxiv:2607.09510 | arXiv copy | CC BY 4.0 | arXiv | https://arxiv.org/abs/2607.09510 | read in the licence field of the arXiv record service |
| arxiv:2410.06458 | arXiv copy | CC BY 4.0 | arXiv | https://arxiv.org/abs/2410.06458 | read in the licence field of the arXiv record service |
| arxiv:2604.13092 | arXiv copy | CC BY 4.0 | arXiv | https://arxiv.org/abs/2604.13092 | read in the licence field of the arXiv record service |
| arxiv:2605.19537 | arXiv copy | CC BY 4.0 | arXiv | https://arxiv.org/abs/2605.19537 | read in the licence field of the arXiv record service |
| doi:10.5281/zenodo.25466276 | Zenodo copy | CC BY 4.0 | DataCite | https://api.datacite.org/dois/10.5281/zenodo.25466276 |  |
| arxiv:2410.12207 | arXiv copy | CC BY-NC-ND 4.0 | arXiv | https://arxiv.org/abs/2410.12207 | read in the licence field of the arXiv record service |
| doi:10.1186/1471-2288-13-91 | published copy | CC BY 2.0 | Crossref | https://api.crossref.org/works/10.1186%2F1471-2288-13-91 | Crossref field: CC BY 2.0 (tdm); the article page says the same |
| arxiv:2509.21791 | arXiv copy | CC BY-NC-ND 4.0 | arXiv | https://arxiv.org/abs/2509.21791 | read in the licence field of the arXiv record service |
| doi:10.18653/2026.aacl-long.209 | published copy | CC BY 4.0 | page | https://aclanthology.org/2026.aacl-long.209/ | general statement for ACL material since 2016; no licence field at Crossref |
| doi:10.1002/(sici)1097-0258(19981130)17:22<2635::aid-sim954>3.0.co;2-c | published copy | publisher's own terms, no open licence recorded | Crossref | https://api.crossref.org/works/10.1002%2F%28sici%291097-0258%2819981130%2917%3A22%3C2635%3A%3Aaid-sim954%3E3.0.co%3B2-c | only a text-mining licence address at Crossref; the publisher page refused the request (403) |

### "None found" before

| work_key | copy | licence | license_from | address | note |
|---|---|---|---|---|---|
| doi:10.1109/icse.2013.6606619 |  | none found |  | https://api.crossref.org/works/10.1109%2Ficse.2013.6606619 | no licence field at Crossref; the publisher page gave no text |
| doi:10.1162/comj_a_00147 |  | none found |  | https://api.crossref.org/works/10.1162%2Fcomj_a_00147 | no licence field at Crossref; the publisher page refused the request (403) |
| doi:10.1162/comj_a_00359 |  | none found |  | https://api.crossref.org/works/10.1162%2Fcomj_a_00359 | no licence field at Crossref; the publisher page refused the request (403) |
| doi:10.1525/mp.2021.38.5.473 |  | none found |  | https://api.crossref.org/works/10.1525%2Fmp.2021.38.5.473 | no licence field at Crossref; the publisher page refused the request (403) |
| doi:10.24963/ijcai.2023/640 | published copy | no licence named, copyright IJCAI | page | https://www.ijcai.org/proceedings/2023/640 | replaces "none found" |
| isbn:0-201-10715-5 |  | none found |  |  | the book page refused the request (403) |
| openalex:w2111087562 |  | none found |  |  | USENIX page of the talk read: no licence statement, only a copyright line of the site |
| thesis:anders2007-strasheela |  | none found |  |  | the project page refused the request (403) |
| url:cs.purdue.edu/homes/bb/cs542-20spr/readings/cc/granularity-locks.pdf |  | none found |  |  | a course copy; no page to ask |
| url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf |  | none found |  |  | start page of the site only: no statement; inner pages not read |
| url:music-encoding.org/conference/abstracts/abstracts_mec2019/the%20effects%20of%20translation%20between%20the%20humdrum%20%20lilypond%20%20mei%20%20and%20musicxml.pdf |  | none found |  |  | the folder page does not exist (404) |
| url:usenix.org/legacy/event/atc11/tech/final_files/guoengler.pdf | published copy | free to read, no licence named | page | https://www.usenix.org/conference/usenixatc11/cde-using-system-call-interposition-automatically-create-portable-software | USENIX page: committed to Open Access; replaces "none found" |

### OpenAlex label compared, publisher copy

| work_key | copy | licence | license_from | address | note |
|---|---|---|---|---|---|
| doi:10.3389/fdigh.2018.00025 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.3389%2Ffdigh.2018.00025 | Crossref field: CC BY 4.0 (unspecified) |
| doi:10.1145/3635636.3656195 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1145%2F3635636.3656195 | Crossref field: CC BY 4.0 (vor) |
| doi:10.1145/3777912.3839823 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1145%2F3777912.3839823 | Crossref field: CC BY 4.0 (vor) |
| doi:10.3390/a7010166 | published copy | CC BY 3.0 | Crossref | https://api.crossref.org/works/10.3390%2Fa7010166 | Crossref field: CC BY 3.0 (vor) |
| doi:10.1007/s42979-022-01220-y | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1007%2Fs42979-022-01220-y | Crossref field: CC BY 4.0 (tdm), CC BY 4.0 (vor) |
| doi:10.3389/fpsyg.2021.694927 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.3389%2Ffpsyg.2021.694927 | Crossref field: CC BY 4.0 (vor) |
| doi:10.3389/fpsyg.2023.1175682 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.3389%2Ffpsyg.2023.1175682 | Crossref field: CC BY 4.0 (vor) |
| doi:10.1073/pnas.2304862120 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1073%2Fpnas.2304862120 | Crossref field: CC BY 4.0 (vor) |
| doi:10.1145/2976749.2978363 | published copy | CC BY-NC-SA 4.0 | Crossref | https://api.crossref.org/works/10.1145%2F2976749.2978363 | Crossref field: CC BY-NC-SA 4.0 (vor) |
| doi:10.3389/fpsyg.2017.00416 | published copy | CC BY 4.0 | page | https://www.frontiersin.org/journals/psychology/articles/10.3389/fpsyg.2017.00416/full | no licence field at Crossref |
| doi:10.18653/2026.aacl-short.22 | published copy | CC BY 4.0 | page | https://aclanthology.org/2026.aacl-short.22/ | general statement for ACL material since 2016; no licence field at Crossref |
| doi:10.1145/3706598.3713581 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1145%2F3706598.3713581 | Crossref field: CC BY 4.0 (vor) |
| doi:10.18653/v1/2024.acl-long.826 | published copy | CC BY 4.0 | page | https://aclanthology.org/2024.acl-long.826/ | general statement for ACL material since 2016; no licence field at Crossref |
| doi:10.1007/s10618-022-00835-2 | published copy | CC BY 4.0 | Crossref | https://api.crossref.org/works/10.1007%2Fs10618-022-00835-2 | Crossref field: CC BY 4.0 (tdm), CC BY 4.0 (vor) |

## Not done

- No product program or test was run. The test rows show what the product should give, not what it gives.
- Hollander and Wolfe's book was not opened; its example is quoted from Geyer's course page.
- No published Hodges-Lehmann interval at level 0.90 was found, the level the product uses for its equivalence decision.

## Plan, written before any example or record was looked up

**Part 1.** Methods found by reading the code: the paired difference uses Newcombe's methods 8 and 10; the Hodges-Lehmann
interval comes from the ordered pair averages with exact signed-rank probabilities (and, in one command, a bootstrap instead);
the single proportion uses the Wilson score interval without continuity correction and Clopper-Pearson.
For each I look for a published source that prints the input and the interval. A match needs the same continuity and zero rule, and
my own calculation, written from the definition, must equal the printed limits at the precision printed. A neighbouring method
is reported as such and is no match.

**Part 2.** Seen before this plan: the generated register (`sources.json`) has no work without a licence statement, because
`doc3-licences.tsv` was filled earlier today. What has no usable note is counted by script: works the papers cite outside the
register, and rows marked "none found". Those come first. After them, works whose only note is an OpenAlex label are compared with
the arXiv or Crossref record, up to 60 works or 10:25. Three works with a known licence are asked first as the method check.

**Part 2, choice of works, fixed before any request.** 13 works cited outside the register (`CITED_ONLY` in `build_sources.py`) and
Newcombe 1998; then the works whose row says "none found"; then, up to 60 in all, a random draw (seed 20261223) from the 292 works
whose only note is an OpenAlex label: three of the arXiv copies for every two of the publisher copies (doi.org).

## Second reading by the research lead (2026-12-23)

I wrote the three interval methods and Clopper-Pearson again from their definitions, without looking at the helper's script. All nine rows give the printed limits, with the one exception the page names (NIST, sixth decimal). For the 9 values the order is 6, which the page had left as its own number. I read the 15 values' interval, the median and the reached level in Geyer's notes, and the interval for the 9 values on Geyer's course page. For 1, 97, 1, 1 both methods give 0.873672, so the printed 0.8736 is a slip.

The licence notes are in the register now: 2 rows replaced and 14 added in `doc3-licences.tsv`, and 13 notes at the works in `CITED_ONLY`. The release check reports 0 problems. I did not repeat the licence look-ups. The 106 labels without a comparison stay as they are: 48 of 241 arXiv labels were wrong earlier today, so an OpenAlex label alone is weak evidence.
