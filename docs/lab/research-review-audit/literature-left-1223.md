# Literature register: what is left

Group R100, branch research-runs100, started 2026-12-23 08:34 EST. No product program, no build, no model run.

## Plan (written before any result)

**Question.** For RP-278, 384, 386, 388, 390, 391, 392, 627, 648, 649 and 757: what exactly is still open, can it be done today, and what is
the result?

**Order.**

1. State of each item: its acceptance text against the records as they are on this branch, by a script and not from the older pages.
2. RP-388 and RP-627: the checks that were only run by hand become part of `integrate.py`. Each gets a planted fault in
   `test_integrate_redteam.py`. Then a run on the unchanged tree must leave `git status` empty, before and after the change.
3. RP-384 and RP-386: what the builder still guesses or lacks (type of venue, hash of a compared system, access of a copy, the fixed "540").
   Changed only if a run gives the same register apart from the intended fields.
4. Works that are cited or named but unread or without a copy: at most eight. Order fixed now: first a work whose reading could
   change a sentence of the papers, then a work whose number we quote from an older copy, then the rest.
   Lawful open copies only. A site that refuses an automated request is left alone. "Not possible" with the reason is a result.
5. Ready ledger text for each item, and one line for each step that only a person can do.

**Rules.** A source is judged on text that was read; an abstract is never evidence. Something that speaks against our texts goes first on this page.
A check that finds nothing is only believed after it has found a planted fault. No count of links or works may change without a named cause.
A result I could not confirm is "open".

## Results

Each line says whether I ran, read or inferred it.

### 1. What speaks against our texts

1. **The 22.1% in two papers and in claim C20 is stated too widely (read; arithmetic mine).** Both papers knew Rover et al. 2026 from the
   abstract only. The full text shows that 22.1% equals the mean of two hosted models, GPT-4 and Claude Sonnet 4.5
   (0.443, 0.230, 0.190, 0.020 in its Table 1). A third hosted model, DeepSeek Chat, repeated in 80% and 76% of pairs, and the paper's own row for its
   four hosted models gives 38.3% and 25.5%. The technical report also says "22.1% of 4,104 runs"; the 4,104 are all logged runs, the
   local ones included. Claim C20 is corrected on this branch, the papers need pairs 1 to 4 of section 6.
2. **A prediction interval stood beside the wrong number (read).** In C04, the interval -0.515 to +0.125 of the multi-agent audit (PACE) stood
   behind the mean difference of -0.042. It belongs to the pooled log odds of -0.195. Corrected in the claim record; the manuscript gives only the
   -0.042 and needs no change.
3. **`mgchart-manuscript.md` says "[pending the gated run]" for MG-3666 in four places (ran against a copy of main's ledger).** Main's ledger
   recorded MG-3666 as pass on 2026-12-18 (gate MG-3696, test `cli.factory_parity`). Whether that gate covers the figures of the 400-song
   comparison is a judgement for the author, so there is no pair for it.
4. **44 screening decisions were changed without naming the row they replace (ran).** An earlier hand count had 15. Eight of those 15 are among the
   44; the other seven do not fit the rule (another reason, the same decision, or a wrong key).
5. **Nine screening rows called a work irrelevant to a reason that uses it as evidence (ran).** An earlier page knew five, all in C18.

### 2. What was changed on this branch

| Part | Change | Proof |
|---|---|---|
| `tools/integrate.py` | Eight checks that were run by hand or not at all: record against review; missing source address; fixed words for directness and review state; why a supporting link does not count; faults in contrary lists; changed screening decisions; evidence called irrelevant; paper status words against the ledger. A link that stops counting stops the build before anything is written. | each has a planted fault in the self-test (ran: ok) |
| Contrary entries | All 274 without a review code have one now: 266 reviewed, 8 unreviewed. The source of each verdict is in `review_note`. | 217 from recorded verdicts, 5 from review files, 43 compared today with the archived copy at the place named, 1 with the journal's web page |
| `tools/build_sources.py` | A table for 83 kinds of venue, a table for seven hashes of compared systems, access taken from what the links record, contrary counts from the data instead of a fixed "540 (58 without a copy)". | planted faults (ran: ok); full build in section 5 (ran) |
| `tools/citation_health.py` | Incomplete citing data is flagged: no citing work returned, future year, no venue, no DOI. An address on an unrelated host is not flagged, because no rule tells it apart safely. | planted faults (ran: ok); on the archived file: 22 works with a future year, 27 without a venue, 29 without a DOI |
| Screening tables | 44 `supersedes` entries, nine corrected rows, one licence note (CC BY 4.0 instead of "paywall"). | the checks now find 0 |

The 43 comparisons were made at the named place by text search. They are not a second full reading.

The numbers did not move: 501 links, 392 counted, 313 works, 80 reasons, 0 links without a review (ran, before and after).

**Still reported by the new checks:** 6 supporting links do not count (one finding not fully accurate, five without an archived copy). 136 records
disagree with their review or have no source address: 35 have a stronger label than their review, none of them counted, and 101 have no address. I left
these open because the origin of the file is not proven.

### 3. Works without a copy or read only as an abstract (eight tried)

| Work | Result |
|---|---|
| Rover et al. 2026 (C20) | read in full (main text); CC BY 4.0; changes a sentence, see section 1 |
| Khatchadourian and Franco 2025 (C20) | read, sections 1 to 4 and tables; our sentence holds; three more hosted models added to the record |
| Garcia 2005 (C17) | web page read through a page reader; finding holds, place corrected |
| Palantir 2011 (C04) | not possible: the university repository refused the request (403), the other address is gone (404) |
| Das and Dennis 1997 (C14) | not possible: the repository answered with an empty check page |
| "Reproducible LLM-based measurement depends on the serving stack" 2026 (C11) | not possible: the publisher refused (403). Its data archive on Zenodo is open (CC BY 4.0) and was not opened |
| Constraint-first reranking 2026 (C06, C13) | not possible: CC BY 4.0, but the publisher refused (418) |
| Profile-conditioned composition pilot 2026 (C01) | not possible: CC BY 4.0, but the publisher refused (403) |

After a refusal I did not ask that site again. Two files wait for the archive: `2511.07585v1.pdf` (sha256 76f63a33...) and `rs-9096283.pdf` (sha256 ad01c1ec...). The
full hashes are in the access notes of C20-R1.

### 4. The eleven items

| Item | Still open | Proposed state |
|---|---|---|
| RP-278 | nothing: seven links reviewed on 12-22, a new manifest with 392 of 392 hashes, Jaques et al. checked again | done |
| RP-384 | seven editions, one author list and two names that no record gives | done, with that rest listed |
| RP-386 | 15 works without a copy, two of them ready for the archive | done once those two are archived |
| RP-388 | 8 entries of replaced reasons that nobody reviewed; they are not used | done |
| RP-390 | version-control and co-design texts for C04 to C06; the refused works of section 3 | pending |
| RP-391 | the ledger field for C14-R1 (2 counted works, both direct) | done with the text below |
| RP-392 | published versions of SeraEdit and M6(GPT)3: both publishers are closed to us | done, with that as a stated limit |
| RP-627 | nothing | done |
| RP-648 | three includes without a finding (two C04, one C13); 45 dismissed rows | pending |
| RP-649 | three failed searches of C16; dismissed works unread | pending |
| RP-757 | cycle index, generated views, document header, artifact manifest, evidence backup | pending |

**Ready ledger text**

- RP-278: "The seven links were reviewed on 2026-12-22 (none counts, no archived copy). The manifest of 2026-12-22 pins 392 of 392 counted links with
  matching hashes. Jaques et al. 2017 was checked again: supports narrowly."
- RP-384: "The kind of venue comes from a table for 83 works; incomplete citing data is flagged. No record gives seven editions, one author list and two names."
- RP-386: "The builder has a table for the seven hashes and records access from the links. 15 works have no copy, each with a reason; two open files wait for the archive."
- RP-388: "All checks run in integrate.py with planted faults: 0 duplicate contrary works, 0 differences in directness, 0 links without review, reasons shown for 6 uncounted links.
  44 `supersedes` entries and 274 review codes were added."
- RP-390: "Eight more works tried on 2026-12-23: three read, five refused by their sites. One changes a sentence (Rover et al. 2026). Open: version-control and co-design texts."
- RP-391: "C14-R1 rests on two counted works, both direct, against a target of three. The node, the manuscript and this field say so."
- RP-392: "All cited method sources are registered and read as far as stated, rank-biserial r and the cluster bootstrap included. The published texts of SeraEdit and M6(GPT)3 could not be opened; the papers cite the versions read."
- RP-627: "integrate.py reports verdict differences, missing addresses, directness words and paper status words against both ledgers, each with a planted fault."
- RP-648: unchanged. RP-649: add "Nine table errors corrected (C08, C13, C14, C18); a check finds new ones."
- RP-757: unchanged.

**Only a person can do**

- Research lead: put the two files into the archive and rebuild the source register there.
- Author of `mgchart-manuscript.md`: decide whether the gate of 2026-12-18 covers the 400-song figures.
- Anyone with library access: Palantir, Das and Dennis, the serving-stack article, SeraEdit and M6(GPT)3 as published.
- Owner: accept or reject the narrowed audit scope (RP-757).

### 5. Checks of the whole

All ran on 2026-12-23 at about 09:01 EST.

| Check | Result |
|---|---|
| Full offline build of the source register against the read-only archive | 5 seconds, no request sent. Same 693 works and the same links. Changed fields: kind of venue (82 works), access (73), copy state of the seven compared systems. Nothing else, compared field by field. |
| Access after the build | 619 works read in full text by the record of a link (688 before), 71 with a copy but no word on how much was read, 3 abstract only |
| Share of preprints | 29.0% (33.5% before). No paper quotes either number. |
| Release check of the register | 0 problems, 678 of 678 copies with the recorded hash |
| Two keys for one work | 0 |
| `integrate.py` and the full build, run again on the committed tree | `git status` empty after each |
| A counted link broken on purpose, on a scratch copy | stopped with exit 1, named the link, wrote nothing |
| Pairs of section 6 on scratch copies | each old line found once, line counts equal, `check_tables.py` 0 problems |

The original `integrate.py` also changed no file on the unchanged tree. That was run first, before any edit.

**Not run or not read:** no test of the engineering suite; the supplement of Rover et al. and the appendices of Khatchadourian and Franco; the 101 links
without an address one by one; the 45 dismissed rows of RP-648. A few scripts of one or two seconds ran between 08:50 and 08:58, inside the quiet period.

### 6. Pairs for the papers

None of these lines stands under "Consequences fixed before the runs".

**1. C20, `manuscript.md`**

```text
OLD: the hosted API path identical temperature-0 requests often return different outputs (22.1% exact repeats against 95.6%
NEW: the hosted API path identical temperature-0 requests often return different outputs (exact repeats 22.1% for two hosted models, 76 to 80% for a third and 95.6%
OLD: for local models in one preprint, read as abstract only; Rover et al. 2026), and whether the local Qwen path repeats under fixed hardware,
NEW: for three local models in one preprint; Rover et al. 2026, from its Table 1), and whether the local Qwen path repeats under fixed hardware,
```

**2. C20, `technical-report.md`**

```text
OLD: API-served models repeated their own temperature-0 outputs in 22.1% of 4,104 runs, and locally deployed models in
NEW: two API-served models repeated their own temperature-0 outputs in 22.1% of repeated pairs, a third in 76 to 80%, and three locally deployed models in
OLD: 95.6% (Rover et al. 2026, abstract only, not peer reviewed). In another, two 7-8B models repeated exactly, one of them
NEW: 95.6% (Rover et al. 2026, from its Table 1, not peer reviewed). In another, two 7-8B models repeated exactly, one of them
```

**3. C20, `manuscript.md`** (reference list)

```text
OLD: Research Square preprint, not peer reviewed (abstract read). doi:10.21203/rs.3.rs-9096283/v1.
NEW: Research Square preprint, not peer reviewed. doi:10.21203/rs.3.rs-9096283/v1.
```

**4. C20, `manuscript.md`** (reference list)

```text
OLD: arXiv preprint (AI4F at ACM ICAIF 2025 per the arXiv comment; abstract read). arXiv:2511.07585.
NEW: arXiv preprint (AI4F at ACM ICAIF 2025 as printed on the paper). arXiv:2511.07585.
```

**5. RP-388, `search-design.md`**

```text
OLD: `work_key, title, year, stage (title|abstract|full_text), decision (include|exclude), reason, claim_reason`.
NEW: `work_key, title, year, stage (title|abstract|full_text), decision (include|exclude), reason, claim_reason, supersedes`.
```

## Second reading by the research lead (2026-12-23, 09:03 EST)

- **Pairs 1 and 2 are applied in another form.** They named only the third hosted model, which repeats often (76 to 80%), and left out the fourth, Perplexity Sonar (1 to 10%). Both papers and claim C20 now give the range of all four: 1% to 80%, against 84% to 100% for the three local models. I read Table 1 and recalculated the averages 0.221 and 0.956.
- **Pairs 3 to 5 are applied.** Both papers that were read are in the archive (`c20-rs-9096283.pdf`, `c20-2511.07585v1.pdf`), and the source register is rebuilt.
- **MG-3666:** the marks "[pending the gated run]" stay. The gate of 2026-12-18 ran `cli.factory_parity` on planted catalogues; the figures of the 400 come from a prototype run. `mgchart-manuscript.md` now says so.
- **Read, not repeated:** the new checks in `integrate.py`. Their self-test passes here, and a second run changes no file.
