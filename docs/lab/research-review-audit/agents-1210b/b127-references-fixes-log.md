# b127: References fixes applied from b124

Applies `b124-ms-references-audit.md` to `docs/lab/paper/manuscript.md` (References and the body citations it names) and,
for the same claims and citations, `docs/lab/paper/technical-report.md`. Outcome-blind; no run outputs read. Line endings
kept as found (manuscript CRLF in the working copy, technical report LF). Not committed.

## Counts

| Change | Count |
|---|---|
| Reference entries before / after | 121 / 122 |
| Entry added (Newcombe 1998, after Naruse 2022) | 1 |
| Title corrected (von Rütte et al. 2023: "Expert and Learned Features") | 1 |
| Surname-only author lists completed with full names (b124 C) | 13 (Allmendinger, Bhandari, Elkins, Yuan Gao, Karystinaios, Kim, Liang 2024, Lu 2026, McClellan, Poćwiardowski, Xing, Xu, Yu); Allmendinger also gets its DOI, Yu its pages 246-255 |
| Pages, issue or volume added (b124 C) | 9 (Abraham 9(1):72-83, Gillick PMLR 97:2269-2279, Gray pp. 365-394, Pillai pp. 433-448, Scholak pp. 9895-9901, Shih 25:3495-3508, Sterman 6(CSCW2):1-25, Malandrino 36(4), Yin 3(5)) plus the 2 optional (Louie pp. 1-13, Wu pp. 1-22) |
| Diacritics restored | 4 entries (Atıl 2025; Guimarães in Freitas 2011; Hajič, Novotný, Pokorný in Hajič 2016; Hajič in Mayer 2024) and 9 body citations (manuscript 2, technical report 7) |
| Order fixed | 3 entries moved (C.-Z. A. Huang 2020 after Herremans and Sörensen 2013; Luyu Gao 2023 PAL after Leo Gao 2023, both before Yuan Gao 2026; Wenhao Yang 2026 after Chih-Hsuan Yang 2026) |
| Year suffixes | 4 entries: Gao, Schulman and Hilton 2023a; Gao et al. 2023b (PAL); Yang et al. 2026a (Chih-Hsuan Yang); Yang et al. 2026b (Wenhao Yang) |
| Body citations updated to the suffixes | manuscript 2 (Gao 2023a), technical report 5 (Gao 2023a, Gao 2023b, Yang 2026a, Yang 2026b twice); the old "L. Gao", "C.-H. Yang" and "W. Yang" forms are gone |
| PAL entry: arXiv:2211.10435 added | 1 |
| References preamble sentence added ("The list also serves the technical report, which cites some works not cited here.") | 1 |
| Partly checked claims softened or marked | manuscript 6 places, technical report 3 (below) |

## Partly checked claims (b124 E)

- Laban et al. 2026: manuscript Section 2 (former "four models given generic file and Python tools damaged documents more
  than without tools") and the C05 literature line ("damaged documents more than without them") now say agentic use of
  generic tools "did not improve" results, marked "(abstract)". Technical report Section on tools: same softening; "four
  GPT models" and "no tool checked the content" removed, since the abstract supports neither.
- Liu and Tang 2026 (manuscript C01 falsifier paragraph): the 0.160 baseline kept and attributed to the abstract; best-of-8
  reranking, ABC and 0.393 kept but marked "full text not checked". The technical report's other Liu and Tang numbers
  (0.630, 0.044, 0.970, 0.38, 0.248, 0.281, 0.719, 0.767, 0.580) were outside b124 and are unchanged; they are also not
  checked against a cached full text.
- Rajesh et al. 2026: "(not checked against full text)" added at both manuscript citations and the technical report one.
- SeraEdit "180 invalid patches": marked "not checked against full text" in manuscript Table 1 and at the technical
  report's constructed-error sentence.

## Not changed (listed as b124 asks)

Unverified venue claims, left as printed: Cemri 2025 (NeurIPS D&B), Kapoor 2025 (TMLR), Stechly 2025 (ICLR), Du 2024
(ICML), Leo Gao 2023a (ICML); confirmed only by arXiv comment or journal-ref: Liang 2023 (TMLR), J. Huang 2024 and Gou
2024 (ICLR), Agarwal 2021 (NeurIPS). Biderman 2024 "v3, 31 May 2026" date not verified. McClellan and Morreale 2025
conference year against a 2026 arXiv posting not verified against the AES programme. Books and theses (Anders 2007,
Bernstein et al. 1987, Hudak 2012) checked for title and year only.

Other b124 items not applied: Glatard 2015 first-author-only "et al." (style only); Dai, Zhang and Dannenberg 2020 as an
extra citation at the structure sentence (optional); Okuda and Jo (b124: no change). Name diacritics beyond the three
b124 names (for example Jiří, Müller variants) were not touched.

## Open follow-ups

- Cache the full texts of Laban 2026, Liu and Tang 2026, Rajesh 2026 and the SeraEdit R1 manuscript in `docs/lab/pdf` and
  then remove or confirm the markers.
- The technical report line 22 rule (cites against the manuscript list) is unchanged and now matches the new preamble.
