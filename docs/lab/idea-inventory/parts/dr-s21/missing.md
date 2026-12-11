# dr-s21 missing and partly-done ideas

Slice: docs/lab/paper/sources.csv at f91f77541 (one file, 716 lines, read directly in full).

## Register identity and duplicates
- R-IDEA-42101 (partly done, b:MG-1017): at least 22 works appear twice under different key forms (arxiv: vs doi:10.48550, DOI vs arXiv record), some with different cached files or cache status. The native keys check maps identifier forms but never reports two records sharing one.
- R-IDEA-42102 (partly done, c): 24 works are cached by name only with no hash recorded at read time, including seven compared systems; a swapped file under the same name would pass.
- R-IDEA-42103 (partly done, c): 20 recorded hashes match no cached file; SOURCES.md lists them but none has a disposition.

## Register field honesty and vocabulary
- R-IDEA-42104 (missing, c): access says full_text for 22 works with no cached copy, because access is inferred from having uses rather than from a reading record.
- R-IDEA-42105 (missing, b:MG-1017): 158 uses have an empty directness and one has free text in that slot; no closed-vocabulary check exists.
- R-IDEA-42107 (partly done, c): repository experiment X7 is listed as a literature source; only its key text marks it as not literature.
- R-IDEA-42108 (missing, c): about 21 records have empty authors and year (folded into the title), plus a few field disagreements.

## Review coverage (edit workflow)
- R-IDEA-42106 (missing, c): nine claim links were never reviewed and are not cached; six are music-editing systems or editing benchmarks that could give an outside yardstick for MidiGenesis edit preservation.
