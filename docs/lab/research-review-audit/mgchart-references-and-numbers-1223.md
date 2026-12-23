# References and numbers of the MGChart paper (R116, 2026-12-23)

**Answer.**

- **References.** The paper cites 44 works. 38 have an entry in `bibliography.bib`; the six named in the brief do not. Entries for the six and a full reference section are ready to paste. With them, all 44 have authors, title, year, venue or preprint server, and an identifier.
- **Numbers.** I checked 121 numbers that had no row in the number table. 118 agree, 1 differs, 2 are open. No result of the paper changes.
- **The one that differs:** in appendix A (line 1259) the paper gives the hash 2b8ccd4e for `music-crossing-denominators.tsv`. The file on disk has 6f010e51. It was changed after it was cited; the counts the paper takes from it (15 and 169) are still there.
- **The two open ones:** the hash 56fe4361 of `Fixed timing limits.csv` (file not found) and the decision number 302 (its source is a page I may not open).
- **The paper has no conclusion section.** I used section 5.6 (the fidelity claim, stated once) and section 9 (limitations) in its place.

Files to paste from, all in `C:/GIT/MidiGenesis-tmp/research-r/runs116/`:

| File | Goes to |
|---|---|
| `bibliography-extra-ready.bib` (6 entries) | the end of `bibliography-extra.bib` |
| `reference-section-ready.md` (44 entries, alphabetical, form of `manuscript.md`) | the end of `mgchart-manuscript.md`; then change the comment in line 8 |
| `lineage-new-rows.tsv` (36 rows) | `rp289-number-lineage.tsv` |
| `lineage-replacement-rows.tsv` (4 rows) | replace the 4 rows of lines 772 and 1260 that read the older corpus file |

I changed none of these targets.

## Part 1. The six works without an entry

Read on public pages today (DataCite, Crossref, arXiv, project pages) unless the table says otherwise. No work was read in full.

| Work | Venue and identifier | Licence as stated |
|---|---|---|
| Raffel 2016, *Learning-Based Methods for Comparing Sequences...* | PhD thesis, Columbia University; doi:10.7916/d8n58mhv | Lakh MIDI Dataset: CC BY 4.0 (project page) |
| Lee, Ens, Adkins, Sarmento, Barthet, Pasquier 2025, *The GigaMIDI Dataset...* | TISMIR 8(1), pp. 1-19; doi:10.5334/tismir.203; arXiv:2502.17726 | article CC BY 4.0; dataset CC BY-NC 4.0, from our register (S1266, read 2026-12-18), because the dataset page refused today |
| Bertin-Mahieux, Ellis, Whitman, Lamere 2011, *The Million Song Dataset* | ISMIR 2011, pp. 591-596; doi:10.5281/zenodo.1415820 | Echo Nest data under the Echo Nest API terms; tags CC BY-NC-SA 2.0; code GPL (project FAQ) |
| Schreiber 2015, *Improving Genre Annotations for the Million Song Dataset* | ISMIR 2015, pp. 241-247; doi:10.5281/zenodo.1414760 | paper CC BY 4.0; annotations "Research only, strictly non-commercial" |
| Poćwiardowski, Modrzejewski, Tatara 2025, *M6(GPT)3...* | IEEE ICMEW 2025, pp. 1-6; doi:10.1109/ICMEW68306.2025.11152218; arXiv:2409.12638v3 | CC BY-NC-SA 4.0 (arXiv) |
| Xu 2026, *Libretto...* | preprint, arXiv:2606.22708v1 | CC BY 4.0 (arXiv) |

The last two already stand in the reference list of `manuscript.md`, but not in the .bib file.

**Check of the reference section.** 34 of the 44 works have an arXiv number. For 33, title and authors equal the arXiv record. The other one (Wu, Terry and Cai) differs only in "Carrie Jun Cai" against "Carrie J. Cai". The other 10 were compared with the .bib file or the pages above. The order is alphabetical.

### Still open in the references

1. **Last.fm tags (section 4.8) have no reference.** Our register (S1264) says: cite the Million Song Dataset paper and name the web page, http://millionsongdataset.com/lastfm/. That page says "Research only, strictly non-commercial" (read today).
2. **One `[cite]` is left** (line 1191, differential and conformance testing). The brief names no work for it and I chose none.
3. **Names and titles that differ between our own files.** The section follows the .bib file and the public record:
   - CoComposer: "Niki van Stein" (arXiv, .bib) against "Bas van Stein" (`manuscript.md`). `manuscript.md` needs the correction.
   - ChatMusician: "...with LLM" (Crossref, arXiv, .bib) against "...with LLMs" (`manuscript.md`).
   - "Marek S. Tatara" (arXiv, Crossref) against "Marek Sylwester Tatara" (`manuscript.md`).
   - "Raphaël Fournier-S'niehotta" (Crossref) against "Raphael" (both files).
   - Gao, Schulman and Hilton is 2023 here and 2023a in `manuscript.md`. This paper cites one work of that year by them, so no letter is needed.
4. **Venues the .bib file leaves open and public records now name:**
   - Li et al. 2024: Findings of ACL 2024, pp. 3246-3257, doi:10.18653/v1/2024.findings-acl.194.
   - Madaan et al. 2023: NeurIPS 36, pp. 46534-46594. Skalse et al. 2022: NeurIPS, pp. 9460-9471.
   - Wang et al. 2025 (NotaGen): IJCAI, pp. 10207-10215. Zhao et al. (ABC-Eval): ICASSP 2026, pp. 16072-16076.
   - Raffel and Ellis: doi:10.5281/zenodo.1418233.
   - Zhou et al. 2024: "Accepted by ISMIR2024" on arXiv. Zenodo has four records for it, so I chose no identifier.
   - MuPT, ImpossibleBench and Wu et al. 2026: OpenAlex lists ICLR. I did not confirm this on a page of the conference.

## Part 2. Numbers without a row

The table already has 555 rows. Its own check still passes today: 0 failures. I listed every number in the abstract, the introduction, all tables, section 5.6, section 9 and the appendices that no row marks. Most are section, year, list and song numbers. The rest are the 121 below.

### 36 numbers that a formula can recompute: all agree

They are in `lineage-new-rows.tsv`, with source, formula, hash and anchor.

| Lines | Numbers | Source |
|---|---|---|
| 34, 884 | 386 scanned, 368 accepted; 222 accepted charts hold 1,679 of the lines | `a-per-chart.tsv` with `check-400.tsv` |
| 94-98, 689, 690, 1259, 1270 | 8 strict steps, 2 prospective | `velterm.tsv` |
| 689 | 0 of the 8 pass E1 | `steps.tsv` 554d438a |
| 1259 | 90.096; 0 of 13 in the official reading | `velterm.tsv` |
| 120, 131, 1231 | 400 charts, 200 and 200, 14 early songs | `check-400.tsv`, `a-per-chart.tsv` |
| 353, 354 | one song each with a hand edit (102, 148) | `a-per-chart.tsv` |
| 487 | 1,000 rows per operator | `results-primary.tsv` |
| 1253, 1255, 1258 | 0 of 2,184; 200 songs, 067 not built; 0 verdict changes | `a-strata.tsv`, `parity-400.json`, `mg3676-rule-version.md` |
| 1263, 1265 | 7 genres pass C6 to C10 in attempt 2; 165 titles equal to the lock | `s9-attempt2.json`, `s9-remedy2-870bf129b1.json` |
| 1276 | 193 open titles, 7 V3 titles | `feasibility-1216.md`, `parents-v3titles.json` |

**Tested.** I added the rows to a copy of the table and ran `number_lineage.py` on it: 531 match, 7 known mismatches, 0 failures. With two planted errors in a copy of the paper (369 for 368, and 1 of 13 for 0 of 13) the check failed on exactly those two.

### 85 numbers for the plain list: 82 agree, 1 differs, 2 open

"Agrees" means that I read the same value in the source. It is not a new calculation.

| Place | Count | What | Result |
|---|---|---|---|
| Lines 82, 105 | 2 | decision 185; one model, claude-opus-5-5 (named in all 400 reply records) | agree |
| Table 2, 353-359 | 11 | 102 with 2 lines, 148, the 18 joined ids, the 9 re-call ids, 009, 112 after three refusals, the ranges of the 92 bend rebuilds, two counts of 1 | agree |
| Table 2a, 281-283 | 13 | hash prefixes of guides, templates, system texts and examples | agree; 0af58319 stands in `reframe-mgchart-study2.md`, not in the .tsv |
| Table 3 and F3 | 2 | velocity 127; the 25% line | agree |
| Table 4, 601-605 | 11 | decisions 128, 142, 140, 147, 153, 160, 184; the limits ±7, 7 and 0.2; the 8 | agree |
| Table 4a, 639-642 | 8 | seven rule hashes; 8 pending titles without a receipt | agree |
| Table 5a, 722-725 | 3 | the limit -0.2; no failed guard, twice | agree |
| Section 9, 1229-1241 | 2 | three workers; decision 228e | agree |
| Appendix A | 22 | hash prefixes of source files | 21 agree; 2b8ccd4e differs (6f010e51 on disk) |
| Appendix A | 4 | commits d94d66ce6, 5a4c65af3e and 6794edcd6; all 400 rows equal on the gated build (compared again today) | agree |
| Appendix A | 5 | decisions 147, 203, 228a; cap about 1,700; floor 155 | agree |
| Appendix A, 1264 | 1 | decision 302 | open: the page it comes from is closed to me |
| Appendix A, 1276 | 1 | hash 56fe4361 of `Fixed timing limits.csv` | open: file not found, already on record |

The Table 5a counts of 15 and 169 candidates already had rows; I read both again and they agree.

### Faults in the number table, not in the paper

1. **Older corpus file.** The rows for 22,202 files and 7,315 artist groups (lines 772 and 1260) read `combined-run/amend18/genre-statistics.json` (fc030899). The paper names 1cb0d0c8, which is `combined-run/genre-statistics.json`. Both files give the same two values. The four replacement rows read the right file.
2. **Wrong source for the hooks.** The rows for 0 of 14 and 0 of 5 (lines 724 and 725) name `music-crossing-denominators.tsv`. That file has no hook column. The source is `reframe-mgchart-study2.md`, line 1551.

### Weak sources that stay as they are

- **397 of 400** (lines 270, 1256): only the statement in `reframe-mgchart-study2.md` line 1524 was read. The named .tsv has no column for it, so nobody can recount it from there.
- **9b1ff2c5**, the hash of the twist list (lines 299, 1257): the file is closed to me. The same hash stands in `reframe-mgchart-study2.md` line 1506. The counts 70, 24, 23 and 23 have rows from another file.
- **991 steps** (lines 77, 700): `research-r8-assessment.md` line 567 says it was counted live on 2026-12-17 at 15:11. No copy of the ledger at that time was kept with a hash.
- **7b695dd1**, only in a comment (line 853): `chart2/lock-r2/SHA256SUMS` has the hash a8502697 today. The 10 files it lists are unchanged. Other line endings do not explain the difference.

## What was not done

- No work was compared with its published version. Two sites refused (dblp and the GigaMIDI page) and were not tried again.
- Numbers in the body text outside the places named above were not listed.
- Pages closed to this task were not opened: `eng-twist-flags.tsv`, `eng-sent-provenance.md`, `research-chart2.md`, `research-lakh.md` and the target-dialogue folder. Where the paper cites them, I used the data file or `reframe-mgchart-study2.md`.

**Run again:** from the root of the repository, `python -I -X utf8 C:/GIT/MidiGenesis-tmp/research-r/runs116/116-newrows.py`, then `python -I docs/lab/paper/tools/number_lineage.py --table C:/GIT/MidiGenesis-tmp/research-r/runs116/116-table-copy.tsv`.

## Second reading (research lead, 2026-12-23)

- **In the paper:** the reference list (44 works) stands at the end, so that no line number of the number table moves. The Last.fm tags are named below it with their web page.
- **The last `[cite]` is gone.** I named no classic work, because none was read; the sentence now says that this literature was not reviewed.
- **Both hashes that differ** are printed with their dates: `music-crossing-denominators.tsv` and the list of lock r2 were rewritten after they were cited. The values used and the ten listed files are unchanged.
- **Number table:** 36 rows added, 4 replaced, the source of 2 hook rows corrected; the check gives 531 matches and 0 failures.
- **Names in `manuscript.md`** follow the public record now (Niki van Stein, Marek S. Tatara, Raphaël Fournier-S'niehotta, ChatMusician "with LLM").
- **Source register:** the longer list made the release check report 16 problems. Seven were published versions or preprints of works it already had, or keys it had not matched yet; nine lines belonged to the four data sources, which now have a short list of their own (`DATA_CREDITS`): credited, not read, no copy kept. The check gives 0 problems again.
- Still open: the numbers in the body text outside the places named above; decision 302 and the hash 56fe4361 cannot be checked by this task.
