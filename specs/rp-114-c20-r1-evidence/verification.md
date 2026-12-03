# Verification: C20-R1 candidates (RP-114)

Date 2026-12-03. Identity by Crossref or DataCite plus OpenAlex (bearer header, never printed). Hashes recomputed with
sha256sum on `docs/pdf/` files. Locators read in text extracted with pdftotext.

| Candidate | Identity | sha256 | Locator read | Placement | Directness | music_domain |
|---|---|---|---|---|---|---|
| Malka et al., MSR 2025 (doi:10.1109/MSR66628.2025.00115; arXiv 2501.15919) | Crossref + OpenAlex W4406884784 match | equal | Abstract, Sec. I: 69-91% bitwise, >99% rebuildable, ~15% of failures from build dates | links | indirect | false |
| Lamb and Zacchiroli, IEEE Software (doi:10.1109/MS.2021.3073045; arXiv 2104.06020) | Crossref + OpenAlex W3155859537 match (2021 online, 2022 issue) | equal | Build timestamps (largest source), build paths; over 95% of 30 000+ Debian packages | links | indirect | false |
| Bittner et al., mirdata, ISMIR 2019 (doi:10.5281/zenodo.3527749) | DataCite + OpenAlex W2991509031 match | equal | Sec. 4.1 Beatles copies (one of four differed), Fig. 2; Sec. 4.2 iKala five loading variants, significant differences | contrary (scope-bounding) | direct | true |
| Chen et al., ICSE 2022 (doi:10.1145/3510003.3510163; arXiv 2202.02326) | Crossref + OpenAlex W4220914596 match | equal | Sec. 3.3: 99.16% vs 98.64%, 48 of 2,500 inconsistent; Sec. 3.6 record-and-replay | contrary | indirect | false |
| Six et al., TISMIR 2018 (doi:10.5334/tismir.4) | Crossref + OpenAlex W2891814689 match | equal | Sec. 3.1: missing details, differing material and tools | excluded: off-reason for R1 (see RP-115, RP-117) | - | - |
| Trisovic et al. 2022 (scout-contra) | - | - | - | skipped: already a counted C20-R1 link | - | - |

## Notes

- The cache file `repro-guix-rb-2501.15919.pdf` is named for Guix, but the study is on nixpkgs (Nix). The entry keeps
  the scout's fields; the note in `verification.notes` records this.
- Directness relabels: none. The scout labels match the C20 rule. mirdata stays direct, but its placement changed from
  support to contrary because R1 excludes data failures.
- `no_direct_search` is not added: C20-R1 has 3 direct counted links. The only direct music-computing entry is mirdata, and
  it is in contrary.
- The note names Bouthillier et al. and Atil et al. These are existing C20-R1 contrary entries, unchanged.

## Red team RP-157 merges (2026-12-03)

| Work | Identity | sha256 equal | Locator read | Placement |
|---|---|---|---|---|
| doi:10.48550/arxiv.2204.07610 (RP-157) | OpenAlex W4224280420 + DataCite | yes (f14c31e3...) | Abstract; p. 5 implementation factors | contrary, direct |
| doi:10.21203/rs.3.rs-11098237/v1 (RP-157) | OpenAlex W7213976253 + Crossref | yes (a69cdd5e...) | Abstract Results/Conclusion | contrary, direct, illustrative |
| doi:10.1145/3697010 (RP-157) | OpenAlex W4402860127 + Crossref | yes (88003da1...) | Abstract; worst-case ratio table | contrary, indirect |
| doi:10.1162/99608f92.5317da47 (RP-157) | OpenAlex W4392681182 + Crossref | yes (7b77f272...) | Abstract | contrary, indirect |

## Round-3 re-review fixes (2026-12-03)

| Work | sha256 recomputed | Change |
|---|---|---|
| doi:10.1145/3510003.3510163 (Chen ICSE 2022) | yes (6f73439c...) | directness direct; pages 2202-2214 |
| doi:10.48550/arxiv.2204.07610 (Gundersen 2022) | yes (f14c31e3...) | directness indirect (review) |
| doi:10.1109/MSR66628.2025.00115 (Malka 2025) | yes (422a48e8...) | cache_file_note (nixpkgs) |
| doi:10.1109/MS.2021.3073045 (Lamb and Zacchiroli) | unchanged | entailment as qualifier; not counted |
