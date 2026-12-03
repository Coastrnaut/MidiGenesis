# Data model: Evidence C01-R4 (RP-041)

Reuses `specs/rp-001-evidence-round2/data-model.md` and the merged-item shape of
`specs/rp-038-c01-r1-evidence/data-model.md`.

## Link (merged): Composer's Assistant
Candidate fields kept (`work_key doi:10.5281/zenodo.10265291`, `arxiv 2301.12525`, cache `arxiv-2301.12525.pdf`,
sha256 `aaeef272...814d20`, locator Sec 1, Sec 6/Table 1, Sec 7/Table 2); `revision: 3`, `merged_from:
"scout-music"`, `verified`; limitations add the version read.

## Link (merged): MusIAC
Candidate fields kept (`work_key doi:10.1007/978-3-031-03789-4_22`, `arxiv 2202.05528`, `version: preprint`, cache
`arxiv-2202.05528.pdf`, sha256 `7ccef1b5...2e033e7`, locator Sec 3/Fig 1, Sec 5.1/Table 2, Sec 5.2/Figs 6-7);
`revision: 3`, `merged_from: "scout-music"`, `verified`.

## Reason C01-R4 (after)
- `links`: DeepBach, AMT, MMM (indirect), SketchNet (direct) + up to 2 direct → up to 6 links, up to 3 direct.
- `argument_note`: <= 4 sentences per research D4.

## Validation
`access == "full_text"`; hash match; no duplicate `work_key`/DOI/arXiv in C01-R4.links (MMM, AMT, SketchNet arXiv IDs
differ from both candidates).
