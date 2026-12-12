# Directness: claim JSONs against REV-02

Research audit, 2026-12-09. Follow-up to the REV-09 narrowings (rev09-narrowings.md (research/paper:docs/lab/research-review-audit/rev09-narrowings.md), commit ce69d9197). That pass saw links marked `direct` in C12-R3 (RetryBench) and C07-R3 (MOODS, SeraEdit) where REV-02 rates no counted link direct. This audit checks every link of C01-C19 for the same kind of mismatch.

This is an audit only. No JSON, register or manuscript file was changed.

## Method

- REV-02 ratings: the `directness` column of [rev02-link-verdicts.csv](rev02-link-verdicts.csv), one row per counted link (392 rows). REV-02 rates `direct` or `indirect` only. The `analogous` and `background` labels in rev09-evidence-separation.csv (research/paper:docs/lab/research-review-audit/rev09-evidence-separation.csv) are REV-09's split of REV-02's indirect links, not REV-02 ratings.
- JSON values: the `directness` field of each entry in `reasons[].links` of `docs/lab/paper/evidence/literature/C01.json` to `C19.json`.
- Each JSON link was matched to the register (`docs/lab/paper/evidence-register.json`) by reason and work key, and each counted link to its REV-02 row. The CSV rows and the register's counted links line up one to one, in the same order.
- Counting rule (`docs/lab/paper/tools/integrate.py`, `countable`): a link counts only if its review verdict is `supports`, its locator and finding are checked, it has full text, and it is not a duplicate in its reason. Directness plays no part in whether a link counts. The register's indirect total uses the review directness, else the JSON value.
- Contrary entries (`reasons[].contrary`) are out of scope: REV-02 did not rate them.

## Result

**Counted links: no disagreement.** All 369 counted links of C01-C19 carry the same directness in the JSON as in REV-02. (All 392 counted links agree, C20 included.) The register's `directness_worker` and review `directness` also match REV-02 on every counted link. The REV-02 corrections were already applied to the JSONs.

**The flagged cases are uncounted links.** C01-C19 hold 94 uncounted links (43 marked direct, 51 indirect). All have review verdict `partial`, except two with no review. REV-02 audited counted links only, so it gives these no rating. RetryBench, MOODS and SeraEdit in C12-R3 and C07-R3 are among them. The assertion outline lists them as "not counted". REV-09's statement that these two reasons have no direct counted link is therefore correct.

Only two of the eight reasons with no direct counted work hold an uncounted link marked direct: C07-R3 and C12-R3. These are the three links in the table.

## The three flagged links

REV-02 gives no rating here. The "REV-02 value" column gives the rating REV-02's own rule and its ratings of the same or similar works would give. REV-02's rule (round 2 addendum): direct if the study tests the reason's mechanism on symbolic music or LLM-driven music, or on the exact property named.

| Claim | Reason | Source | JSON value | REV-02 value | Verdict | Reason | Count effect |
|---|---|---|---|---|---|---|---|
| C12 | C12-R3 | RetryBench (arXiv 2610.15884, Liu, Liu and Lu 2026) | direct | none (uncounted). By REV-02's rule: indirect | REV-02 rule is right: indirect | It scores an LLM agent's choice to retry a tool call after a timeout (pp. 1-2, Fig. 1). R3 concerns an application resending an LLM API call. REV-02 rated the closest counted study, arXiv 2609.29095, indirect for exactly this gap ("agent-to-tool writes, not an application resending an LLM API call"). | None: uncounted (verdict partial). If corrected: 392 links, 317 works, 196 indirect, unchanged. |
| C07 | C07-R3 | MOODS (Bellini, Nesi and Spinu 2002, TOCHI) | direct | none (uncounted). REV-02 rates the same work direct under C09-R2 and C09-R3 | Borderline; lean indirect for R3 | The JSON marks it direct by the C07 music-domain rule, and its own `directness_scope` says partial for R3. The mechanism differs: MOODS enforces per-role, per-symbol-type permission profiles set in advance by an archivist (Sec 4), not locks on accepted units, and its entailment says it "does not freeze specific accepted units". | None: uncounted (verdict partial). If corrected: no change. |
| C07 | C07-R3 | SeraEdit (Gao 2026, SoftwareX; author R1 manuscript) | direct | none (uncounted). REV-02 rates the same work direct under C07-R1, C07-R2 and C07-R4 | JSON is right: direct | On MusicXML edits proposed by an LLM or rules, each patch declares a protected scope, and any event-by-event difference rejects and rolls back the whole patch (Sec 2.2, Sec 3 of the cached text). That is R3's mechanism on LLM-driven music. The gap is scope: per-patch declarations, not persistent locks against other actors. That gap is why the verdict is partial and the link uncounted, not a directness question. | None: uncounted. If it were counted: +1 link, +1 direct, 0 works (already counted in C07), 0 indirect. |

## Side notes (not REV-02 disagreements)

- Three uncounted links have a JSON value that differs from the older round-review `directness` stored in the register: C02-R2 arXiv 2208.14345 (JSON direct, review indirect), C03-R2 doi:10.24963/ijcai.2025/1116 (JSON indirect, review direct), C13-R1 arXiv 2612.00553 (JSON indirect, review direct). These are pre-REV-02 reviews. No count effect.
- Eight uncounted links use a work that REV-02 rates differently under another reason (for example C11-R1 arXiv 2407.01502: JSON direct; REV-02 indirect under C11-R3, C12-R1 and C14-R2). Directness is rated per reason, so these are not errors by themselves.
- 40 other uncounted links in C01-C19 are marked direct and were never audited at source by REV-02. They do not enter any count. If the paper ever cites an uncounted link as direct, it should first get a REV-02-style rating.

## Summary

- Disagreements between the JSON and REV-02 on counted links: **0** of 392 (369 in C01-C19).
- Flagged cases examined: **3**, all on uncounted links that REV-02 did not rate.
- Verdicts: REV-02 rule right (JSON should say indirect) 1 (RetryBench); borderline, lean indirect 1 (MOODS); JSON right 1 (SeraEdit).
- Net count effect of correcting the JSONs: **none**. The register stays at 392 counted links, 317 works, 196 indirect, because directness does not decide whether a link counts and none of these links is counted.
- Optional tidy-up for the research lead: set RetryBench (C12-R3) to indirect and MOODS (C07-R3) to indirect, with a `directness_scope` note. This changes no count and no generated register figure.
