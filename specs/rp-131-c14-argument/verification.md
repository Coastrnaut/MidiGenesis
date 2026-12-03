# Verification trace: RP-131 (C14 node)

Date 2026-12-03. Node written to `docs/lab/paper/argument-nodes/C14.md` (new file, 274 words including the heading,
six fields in house order). Sources: final C14-R1..R4 links and notes in `lit/C14.json` after RP-090..RP-093,
`claim-evidence-matrix.csv` (counted rows), `counterarguments.md` C14, `experiments.md` X7, `argument-map.md` (P5 and
the "P3 needs P5" line), format of `argument-nodes/C03.md`.

| Field | Source trace |
|---|---|
| Final wording | `revised_claim` (conditional), narrowed to "one fixed weighted sum"; X7 condition not met (experiments.md X7 interpretation) |
| Warrant | Counted: Freitas and Guimaraes, Jaques et al. (R1); Akhter et al., Kapoor et al. (R2; Freitas also R2); Mouret and Clune, Pugh et al., QDAIF (R3); Le Digabel and Wild, Sterne et al., Gelbart et al. (R4). Revision-3, marked (unreviewed): MetaCompose, Wu et al., Emmerich and Deutz, Chen and Li, Kulesza and Taskar, Neumann et al. |
| Qualifiers | Allmendinger et al. (C14-R2 contrary, reviewed round 2); R3 author overlap (C14-R3 note); no-direct closures (RP-092, RP-093) |
| Counterargument | `counterarguments.md` C14 entry; Xin et al., Golovin and Zhang (C14-R2 contrary, unreviewed); response: concession plus scope rebuttal |
| Experiments | X7 only: 8 of 10 (range 5-10), median abs rho <= 0.22, 0.68 vs 0.70 (P = 0.15), weights never varied; non-findings stated; X1-X6 do not test selection |
| Edges | C13 (depends), C06 (qualifies selection), C05 (metrics ranked), P5 with C19 (same pillar, no direct dependency); consistent with argument-map.md "P3 needs P5" and C13 node's "supports C14 in part" |

Analyze fix M2 applied: correlations reported as numbers only, read as neither conflict nor agreement; the
nondominated share is described as expected at this pool size. The wording avoids claims beyond the evidence to leave
room for the RP-151 red team (no "better music", no music-domain test claimed, R3/R4 untested by X7).

Not edited: `argument-map.md`, `counterarguments.md`, `lit/C14.json` (by this feature), manuscript. Quotes: none.
Checklist `checklists/argument.md` (0/17 checked) stays open for the independent reviewer.

**Status: node written, awaiting the lead's adversarial check.**
