# Verification trace: RP-113 (C19-R4), 2026-12-03

| Candidate | Identity | Cache (docs/pdf) and sha256 | Locator read | Directness, modality, novelty meaning | Decision |
|---|---|---|---|---|---|
| O'Toole and Horvát 2023, Novelty and cultural evolution in modern popular music (doi:10.1140/epjds/s13688-023-00377-7) | Crossref: EPJ Data Science 12, art. 3, 2023-02-10; OpenAlex W4319879122 (arXiv 2206.07754 is the same work) | epjds2023-novelty.pdf, f2bdd22d...2833 recomputed, equal | Sec. 1 (p. 3); Sec. 6 with Figs. 5-6 (PDF pp. 14-15): 14,248 Hot 100 songs 1974-2013; success rises with novelty, peaks, then declines | Direct (audio features and lyrics); novelty relative to genre and year (a reference set); success is a proxy | Merged into `links` (revision 3, scout-eval) |
| Zioga et al. 2024, liking, learning and creativity in music (doi:10.1038/s41598-024-70027-z) | Crossref: Scientific Reports 14, art. 19048, 2024-08-16; OpenAlex W4401632680 | scirep2024-liking-creativity.pdf, 1e3934d5...6fbb recomputed, equal | Abstract; Results (p. 7): quadratic F(1,39)=21.967 (scout's 21.97 matches), linear F(1,39)=6.660; 40 non-musicians | Direct (symbolic note probabilities from IDyOM; listener ratings); novelty = note-level unexpectedness | Merged into `links` |
| Albury et al. 2023, context changes liking and predictability (doi:10.3389/fpsyg.2023.1175682) | Crossref: Frontiers in Psychology 14, art. 1175682, 2023-11-15; OpenAlex W4388702007 | fpsyg2023-liking-predictability.pdf, cb20ba6c...e462 recomputed, equal | Abstract; Results and Fig. 4 (p. 6): quadratic fit better than linear; ratings shift between the Alone and Combined contexts | Direct (melodies; listener ratings); novelty = rated predictability | Merged into `links` |

None of the three shows a monotonic positive novelty-value relation, so none goes to `contrary` (FR-005); each states
its inverted-U relation in `counterevidence`.

## Claim-level gaps (lead decision 2)

The `gaps` sentence now says Gold et al. 2019 and Cheung et al. 2019 remain unread, and that three other
novelty-and-liking studies were read in full and merged; the change is recorded in `wording_log`.

## Counts

Counted 3 (Ritchie direct; Peeperkorn et al. indirect; Madison and Schiölde direct) + merged pending 3 (all direct).
Dropped 0. Ledger baseline 2/1 versus the matrix's 3/2 is left to the lead.
