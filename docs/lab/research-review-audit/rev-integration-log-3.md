# REV integration log 3: REV-11 manuscript proposals and the R12-M2 pointer

Research, 2026-12-09. Source: [rev11-manuscript-proposals.md](rev11-manuscript-proposals.md) (line numbers there refer
to 084b19890; every edit below matched on the quoted old text, with a line break read as a space, and required the
anchor to occur exactly once). Plus the "Also" note of R12-M2 in
[rev12-manuscript-proposals.md](rev12-manuscript-proposals.md). Only `docs/lab/paper/manuscript.md` was edited.

## Applied

| P | Place | Anchor (matched once) | Note |
|---|---|---|---|
| P01 | Section 8.2 | end of item 17 "...(Section 5.8, deviations 23-25)." + "18. **[RC1 SLOT J," | New item 18 "Literature audit scope"; the Slot J item is renumbered 19. No other text cites Section 8.2 item 18. |
| P02 | Reproducibility statement, first paragraph | "A match between two recorded hashes is not a check of the bytes." | The proposal's anchor "...the licence classes." is now followed by the tr-x2 P2 sentences ("Its Table T12 ..."), whose "Its" refers back to technical report Section 11. The sentence therefore goes at the end of the paragraph, after the tr-x2 text, not between. |
| P25 | same paragraph | after P02 | As proposed. |
| P05 | Section 8.1, "Simulated reviews" | "...the fact audit is in technical report Section 10." | As proposed. |
| P06 | Section 8.1, "Construct validity" | "...so they measure agreement with the plan." | As proposed. |
| P10 (a) | Section 6.1 | "...outside the main text (technical report Section 7.2)." | Part (a) only; see "Held" for part (b). |
| P20 | Section 6.1 | after P10 (a) | As proposed. |
| P21 | Section 6.1 | after P20 | As proposed. |
| P16 | Section 4.2 | "...operator environment as recorded per run.]**" | New paragraph after the Slot B placeholder. P11 (held) is to go between the placeholder and this paragraph when it is filled. |
| P17 | Section 4.5, "Summary of items 26-41" | "Item 41 lets Round 8 merge into main once the evidence lane has ended, and keeps steps W, Linux and macOS on the frozen commit and stored outputs." | The paragraph already ended with an item 41 sentence (an earlier pass). Appending P17 would state item 41 twice, so the existing sentence was replaced by P17's two sentences, which add what was missing (research's ruling, the MIDI lane still running, the binaries). The heading stays "items 26-41" (its change to 26-42 is part of held P12 (c)). |
| P18 | Reproducibility statement, "Planned reproduction order" | "None of the three is an independent-group reproduction (item 11)." | As proposed. |
| P19 | same paragraph | "**Planned reproduction order.** The owner fixed" | Inserted after the bold label, before "The owner fixed". |
| P23 | Section 10.3 | "Results will hold for this list of research-written briefs only." | As proposed. |
| P24 | Section 10.3 | after P23 | As proposed. |
| R12-M2 "Also" | Section 7.3, "Metrics (C13)" | "so the velocity failure could partly be a serialisation effect (Section 5.6)." | Now "...a serialisation effect, though the metric's formula also predicts it (see Section 5.6 for why the formula predicts it)." No new numbers; the old bare "(Section 5.6)" is replaced by the pointer. |

## Skipped: already in the manuscript

| P | Check |
|---|---|
| P04 | rev09 P1 wording is in Section 8.2 item 15 in full (counting rule, 196 of 392 indirect, 240 links and bounds 120-300, 317 works, 239 capped, "(10 at the last regeneration)"). |
| P07 | rev16 Figure 2 and its caption are in Section 4.4 (Figure 2, "Units at each boundary of the pipeline at the pinned build", caption ending "...not independent samples (Section 4.4)"). |
| P08 | tr-x2 P1 is in Section 5.2 ("The registration asks a directional question ... not a deviation)."). |
| P09 | tr-x2 P2 is in the reproducibility statement ("Its Table T12 says which object ... not a check of the bytes."). |

## Skipped: no anchor in the named section

| Item | Reason |
|---|---|
| R12-M2 "Also", Section 8.1 | Section 8.1 does not state the velocity failure: its X6 sentence is "X6 confounds perturbation with re-serialisation" (Internal validity). The rule was to add the pointer only where the section states the failure, so nothing was added. Not edited either (outside the two named sections): Section 7.2 ("alignment failed velocity invariance (Section 5.6)") and Section 8.2 item 4 ("one failed velocity invariance"). |

## Held for post-run fill

| P | Waits for |
|---|---|
| P10 (b) | The per-entry "Disclosures (pre-run)" sentences go beside the Slot D, E and H values, which do not exist yet. |
| P11 | [confirm] fill sheets 6.1 (root_head; first-attempt folders and codes). |
| P12 (a)-(e) | [confirm] fill sheets 6.2; includes the "Summary of items 26-42" heading change and the item 42 rows. |
| P13 | [confirm] fill sheets 6.1, 6.4 and 6.5. |
| P14 | [confirm] fill sheets 6.6. |
| P15 | [confirm] fill sheets 6.1 (quiet window intact). |

P03 and P22 are unused in the source and need nothing.

## Constraint check after the edits

- Line endings: CRLF throughout (0 bare LF), 1523 lines.
- Exactly one "## 5. Results".
- `r6:` 0, `<!--` 0, `[@` 0.
- `doi:` 73 and `arXiv:` 85, unchanged; no applied proposal adds an identifier.
- Tables 1-11 and Figures 1-2 appear in order; no table or figure was added.
