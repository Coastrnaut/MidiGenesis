# REV-09: proposed manuscript wording (counting rule, bounds, unreviewed links)

Research audit, 2026-12-09. Proposals only: `docs/lab/paper/manuscript.md` is not edited here. Line numbers are of manuscript.md on research/paper at a0c1cff24. Evidence for every figure is in [rev09-evidence-separation.md](rev09-evidence-separation.md) sections 8-10. Each proposal names the section it rests on.

Nothing here needs RC1 run outputs.

Correction (2026-12-09, red team rev-tonight-redteam.md m4, m7). Old P1 text: "A link counted when an independent
review read it in full and judged that it supports its reason. Whether it bears directly or by analogy was recorded but
did not decide the count". The counting tool does not check reviewer independence (`integrate.py:31-39`; independence
is procedural, search-design.md:44-45), so P1 now says "a link review recorded it as read in full (`access =
full_text`) and supporting", and names background beside analogy. Old P2 text: "Half of the 392 counted literature
links (196) bear on their reason only by analogy (limitation 15)." The 196 are 118 analogous and 78 background
(REV-02), and background is not analogy; P2 now gives the split.

## P1. Limitation 15: add the counting rule, the bounds and the unreviewed links

Closes 2.1-b, 2.1-c and 2.1-d in the manuscript ([rev18-reconciliation.md](rev18-reconciliation.md):86-88).

Old (manuscript.md:1093-1096):

```
15. **Thin direct literature for some claims** (REV-09 audit of the 392 counted links). By direct evidence, the
   weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes from outside music (general LLM
   systems and other fields). 8 of the 80 reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2,
   C12-R3, C18-R3 and C19-R1; analogous or background sources fill their two-work minimum.
```

New:

```
15. **Thin direct literature for some claims** (REV-09 audit of the 392 counted links). A link counted when a link
   review recorded it as read in full (`access = full_text`) and supporting its reason. Whether it bears directly, by
   analogy or as background was recorded but did not decide the count, so 196 of the 392 are indirect. By direct evidence, the
   weakest claims are C07, C09, C08, C19 and C03. C12's direct evidence all comes from outside music (general LLM
   systems and other fields). 8 of the 80 reasons have no direct work: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2,
   C12-R3, C18-R3 and C19-R1; analogous or background sources fill their two-work minimum. The plan aimed at 2-3
   works per reason (240 links, bounds 120-300), but only the two-work minimum was enforced. Review and red-team
   rounds added links, so the 392 come from 317 distinct works; capped at three per reason they would be 239. The
   link count is therefore not a measure of support. Proposed links with no review for the reason they sit under
   (10 at the last regeneration) are not counted.
```

Sources:
- counting rule, directness not a condition: section 8 ([../paper/tools/integrate.py](../paper/tools/integrate.py):278-284, 346-349; [../paper/search-design.md](../paper/search-design.md):44-46);
- 196 indirect, 392 counted, 317 works: [../paper/validation-report.md](../paper/validation-report.md):6-9;
- 240 target and 120-300 bounds, minimum only enforced: section 9 ([../engineering/research/research.md](../engineering/research/research.md):21; [../paper/tools/integrate.py](../paper/tools/integrate.py):364, 479);
- 239 when capped at three: section 9 (matrix rows with `counted = True`);
- 10 unreviewed, none counted: section 10 ([../paper/validation-report.md](../paper/validation-report.md):8; [../paper/claim-evidence-matrix.csv](../paper/claim-evidence-matrix.csv) rows 26, 27, 96, 118, 122, 177-179, 315, 316).

Note on "10": the review's "two unreviewed links" were RoCo (C04-R3) and AGDebugger (C05-R4). Eight more were added on 2026-12-09 (literature sweep and R08 full reads). The proposal gives the current figure and does not name the works, since none is cited in the manuscript. If the register is regenerated before the text is applied, take the figure from validation-report.md line 8.

## P2. Introduction: tie the analogy sentence to the count (optional)

Old (manuscript.md:90):

```
Literature motivates each design choice, often by analogy from other fields; it is not evidence about this system.
```

New:

```
Literature motivates each design choice, often by analogy from other fields; it is not evidence about this system.
Half of the 392 counted literature links (196) are indirect: 118 by analogy, 78 as background (limitation 15).
```

Source: [../paper/validation-report.md](../paper/validation-report.md):6, 9; section 8; the 118 / 78 split is in the rev09-evidence-separation.md Summary (REV-02 rating). Apply only with P1, since it points to limitation 15.

## Not proposed

- No change to any count, link, verdict or reason. RoCo and AGDebugger stay uncounted. A link review under their current reasons is the only route to counting either one, and neither got a `supports` verdict when read (section 10).
- No new deviation entry: [../paper/deviations.md](../paper/deviations.md) is a registered file and is not edited. The bounds overrun stays in rev09-evidence-separation.md section 6, row 1.
- research-review.md:69 still says "179 indirect links". That is the review's own text at the time; the current figure, 196, is in rev18-reconciliation.md:50.
