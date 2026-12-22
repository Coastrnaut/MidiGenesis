# RP-276: one work under two keys in the source registers (2026-12-22)

Ledger item RP-276 (parent RP-174) asks for a register check that flags duplicate ids, DOIs, arXiv ids and normalised
titles, and for the four bibliography duplicates and the named register duplicates (ComposerX, Yuan, Text2midi,
ChatMusician and others) to be merged.

## Checker

`docs/lab/paper/tools/build_sources.py --check-duplicates [--jsonl FILE]` (added to the existing source-register
builder, standard library only, read-only, no network; run with `python -I`). It checks three files and exits 1 on any hit:

- `sources.json` works and `evidence-register.json` works: two records sharing a work key, DOI, arXiv id (an arXiv DOI
  `10.48550/arxiv.N` counts as arXiv id N) or normalised title (lower case, letters and digits only, titles over 12
  characters). A record may list the keys it absorbed under `aliases`; their identifiers count as the record's own,
  so an alias that comes back as a separate record is flagged.
- `bibliography.bib`: a key defined twice, an alias in an `ids = {...}` field that is also an entry key, and two
  entries sharing a DOI, arXiv id (eprint, arXiv DOI or arXiv URL) or normalised title.
- `--jsonl FILE` (repeatable): any other JSON-lines source register with `id`, `doi`, `arxiv`, `title` fields. A DOI
  of `none` is treated as empty.

Planted check (scratch copy): an alias reused as a record, a title repeated with other punctuation, and a removed bib
key brought back all gave exit 1. On the register as it stood before the merge (3aa16c482e~1, also the copy on main)
it flags 20 of the 22 pairs below and the 4 bibliography pairs (63 identity hits). The other two (Missing Melodies,
the symbolic music survey) share no identifier and their titles differ, so it misses them; they were found by the
earlier loose title check. On research/paper at 0786b94713 it reports 0 (693 register works, 388 evidence-register
works, 326 bib entries).

## Merges: already done on research/paper

The merges were already made by commit 3aa16c482e (2026-12-12 14:48 EST, "Register: one key per work ..."), which
renamed the keys in the claim and review records together (renaming only the claim records would have dropped the
counted links from 392 to 378, findings/lit-outcomes-2026-12-12.tsv row 2) and regenerated the derived files. This
task made no further register edits. No pair sat inside one reason, so no link had been counted twice. Counted links
stayed 392, indirect 196. Works with a counted link went from 317 to 313. Old keys are recoverable from that diff:

| Dropped key | Kept key |
|---|---|
| doi:10.48550/arxiv.2404.18081 (ComposerX) | doi:10.5281/zenodo.14877425 |
| doi:10.48550/arxiv.2506.09501 (Yuan 2025, nondeterminism) | doi:10.52202/085713-5653 |
| arxiv:2412.16526 (Text2midi) | doi:10.1609/aaai.v39i22.34516 |
| acl:2024.findings-acl.373 (ChatMusician, Yuan 2024) | doi:10.18653/v1/2024.findings-acl.373 |
| arxiv:2008.01307 (Jazz Transformer) | doi:10.5281/zenodo.4245389 |
| arxiv:2311.01616 (Gui, FAD) | doi:10.1109/icassp48485.2024.10446663 |
| arxiv:2503.13657 (Cemri) | doi:10.52202/085713-4082 |
| doi:10.48550/arxiv.1709.06560 (Henderson) | doi:10.1609/aaai.v32i1.11694 |
| arxiv:2412.04100 (Missing Melodies) | doi:10.1609/aies.v9i3.43269 |
| doi:10.1145/3597493 (symbolic music survey) | arxiv:2011.06801 |
| doi:10.48550/arxiv.2010.06230 | arxiv:2010.06230 |
| doi:10.48550/arxiv.2103.03098 | arxiv:2103.03098 |
| doi:10.48550/arxiv.2210.02829 | arxiv:2210.02829 |
| doi:10.48550/arxiv.2402.08115 | arxiv:2402.08115 |
| doi:10.48550/arxiv.2405.14782 | arxiv:2405.14782 |
| doi:10.48550/arxiv.2407.14364 | arxiv:2407.14364 |
| doi:10.48550/arxiv.2607.11334 | arxiv:2607.11334 |
| doi:10.48550/arxiv.2608.21678 | arxiv:2608.21678 |
| doi:10.48550/arxiv.2609.23665 | arxiv:2609.23665 |
| doi:10.48550/arxiv.2609.34994 | arxiv:2609.34994 |
| doi:10.5281/zenodo.1416969 (inter-rater agreement) | doi:10.5281/zenodo.1416970 |
| url:usenix.org/conference/atc20/presentation/rebello (fsync) | doi:10.1145/3450338 |

Bibliography: Cemri2025whyx, Deng2024composerxx, Gui2024adaptingx and Wu2020thex were removed; Cemri2025why,
Deng2024composerx, Gui2024adapting and Wu2020the were kept. No live file on research/paper cites a removed key
(only the idea inventory rows that quote the finding).

## Not done or open

- The register records carry no `aliases` list and the bib entries no `ids` field: the dropped keys live only in the
  3aa16c482e diff and the table above. The checker accepts both if added later.
- The fsync pair keeps the ACM TOS DOI although the record says the USENIX ATC 2020 paper was read; the TOS article is
  an extended version. Whether the Zenodo pair 1416969/1416970 is a concept and version DOI was not checked against
  DataCite (no network used). Both open.
- Not checked: the engineering register docs/lab/engineering/research/source-register.md (markdown, not JSON lines).
  On main, the engineering register tools/repo_check/data/research/register/sources.jsonl gives 25 equal-title
  pairs (for example S313/S380, S459/S651) when run with `--jsonl`. That register is engineering-owned and was not
  edited.
- The other findings of RP-276 (i7576: "Anon ()" lines and "Last, First" authors; i7657: repeated contrary
  entries inside one reason) and the one-entry-per-line layout of i41723 are outside this acceptance and were not
  changed here. findings/lit-outcomes-2026-12-12.tsv rows 3-5 give their state.
