# Follow-up work that was named and never entered (R95, 2026-12-23)

Branch research-runs95, from origin/research/paper at 32d2066fed. Items RP-786, RP-787 and RP-788.

## Plan (written 08:06 EST, before any row was sorted)

Documents only. No product program, build, test, model or provider. Papers, ledgers, frozen plans and `screening.csv` are not edited;
every change is a proposal.

1. **RP-786.** One line per question of RP-380 (9), RP-381 (10) and RP-382 (12). For each: read the finding, look for a page, entry
   or test that already answers it, and give one verdict from this list, fixed now:
   - *answered*: a page holds the result (page named);
   - *script*: a command that exists could answer a proxy today (command named, and what the proxy does not show);
   - *blocked*: the question is about what people hear, prefer or understand, and no participants are allowed;
   - *engineering*: it asks whether the program does something, and an engineering id holds it.
   A proxy is never called an answer to the listening question. A question may be blocked and have a proxy: then both are said.
2. The eight features of RP-651: search the reviewers' own register for the ask. Verdict: quoted ask, covered by an id, or no ask found.
3. The seven gaps of RP-645 and the two studies of RP-488: a ruling each, with its place.
4. **RP-787.** Find each of the ten asks in the latest draft of the 400 USD study and in the engineering ledger. Ready text for those that
   stand nowhere.
5. **RP-788.** The six `defer` rows: what was read since; the exact new row.
6. **Check of the method.** Eight verdicts chosen with seed 1223: look for the opposite.

Every finding says "ran", "read" or "inferred". "Not found" names where it was looked for. Sources that lie only in `docs/lab/owner` stay closed and are named.

---

# Results (2026-12-23, 08:06 to 08:27 EST)

## Answer

- **RP-786.** All 48 lines have a verdict. Of the 31 questions, 5 are answered in what a program can measure, 23 are blocked because
  only listeners, musicians or a person at the screen can answer, and 3 are for engineering. No listening question was turned into a number.
  Of the eight features, none has an ask behind it: "no ask found" eight times, with the ids that cover each. The seven gaps and two studies have a ruling.
- **RP-787.** Of the ten asks, 4 are built or already in the draft, 3 have ready text below, 1 needs a new engineering item, and 2 have no
  place in version 7.1 because the draft no longer has the thing they speak of.
- **RP-788.** All six works have been read since, the two repeat-safety works too. Six new rows are below.
- **Papers.** Five sentences are out of date. The pairs are in `named-follow-ups/pairs.md` (tried: each text found once, line counts
  equal, table check 0 problems).

## Answers that change a sentence in the papers

**1. An edit in one section leaves the other sections alone (ran).** The manuscript says this is untested, twice. I recounted the saved
songs of RP-606 with `named-follow-ups/cells.py` (build a9fe87a1e0, not gated). A cell is one part in one section. The edit was TENSION 0.8
in section 2 only.

| 28 songs, seeds 7101 to 7110 | Cells | Changed |
|---|---|---|
| Other sections, all cells | 394 | 0 |
| Of these, cells whose notes depend on the seed (23 songs) | 189 | 0 |
| Section 2 itself | not counted | 75 |
| Planted fault: the edited song made with the next seed | 394 | 189, exactly the seed-dependent ones |

The page of RP-606 already gave 0 of 280 versions. New here is that the zero is not empty: 189 cells could have changed. Limits: one kind of
edit, made-up songs, exploratory, and not the pinned build. For 0 of 23 songs the upper 95% limit is about 0.15.

**2. False refusals under locks (read).** Two sentences call them unmeasured or untested. RC1 entry E06 has since measured one case: 0 of 300
allowed one-note edits beside a region lock were refused. RP-397 found one command that fails: `auto revise` was refused on all 28 songs when the lock
was on another part. MG-4158 (pass) has repaired it. RP-679: with `--merge-stale`, 53 of 53 late edits with no shared note were accepted.

## RP-786: the 31 questions

"Blocked" means: people would have to hear, prefer, understand or play, and no participants are allowed. The owner ruled that the private listening session
is never cited (RP-376). A *proxy* is what a program can say about the subject. It is never the answer. All lines are read unless marked "ran".

### RP-380: listening (9)

| # | Question, short | Verdict | Proxy or what exists |
|---|---|---|---|
| 1 | Does minimal graph cost sound smooth? (MG-240) | blocked | `studio metrics batch` gives leap sizes. Small leaps are not "smooth" |
| 2 | How does the spectral formula sound on a piano? (MG-242) | blocked | none useful |
| 3 | Whole-arrangement against excerpt ratings, shuffled sections as control | blocked | RP-499: which metrics notice a shuffle. E41: 44 section-order relations stay unchecked |
| 4 | Can musicians tell a near-identical pair apart? | blocked | RP-315: how far the metrics move for such pairs |
| 5 | How is novelty received? | blocked | none |
| 6 | How fast is a hook recognised? | blocked | none; hook share says how often it returns, not whether it is heard |
| 7 | Can a listener hear an open from a closed phrase ending? | blocked | RP-401: the program's own check misses open endings when chord names are used (MG-2036, pending) |
| 8 | Mild render distortion against timing variation | blocked | none |
| 9 | The same notes on two patches: which line is the main one? | blocked | RP-505 and RP-604 count register collisions only |

### RP-381: ratings and comparisons (10)

| # | Question, short | Verdict | Proxy or what exists |
|---|---|---|---|
| 1 | Does a preference ranking carry over to other sections? (MG-504) | blocked | none; it needs a person's choices |
| 2 | Blind inspection of the specialist roles' critiques (MG-614) | blocked | RP-314: no stored critique exists to be judged |
| 3 | Candidate selection against listeners, with missing votes | blocked | The ranked baseline is done (X7, E11, RP-568). The report of missing votes is RP-377 |
| 4 | Musician floors and benefit for E11 | blocked | E11 ran without musicians. Its four rankers could not differ in pass value, by construction (0 of 48 pools) |
| 5 | Structural checks against intent: a valid but unwanted chorus | blocked | RP-401 for the structural side: 4 of 11 pairs right |
| 6 | Is a lower-deviation edit liked better? | blocked | none |
| 7 | The generator against both references | blocked | The rule "no significant difference is not equivalence" is in RP-413 |
| 8 | A track that splits opinion and one that does not, with the same mean | engineering | A way to report spread, not a study: RP-377 holds it |
| 9 | Minimum structure against the named form, metre and length | answered | RP-215: 28 of 28 songs as declared, 145 of 145 sections. From the notes alone: 15 of 24. Quality stays blocked |
| 10 | Engines on one brief, paired seeds, rephrased briefs | answered | RP-601: one seed gives the wrong order or a tie in 17 of 149 clear cases. RP-409: 356 of 465 stated values read right. Preference flips stay blocked |

### RP-382: workflow (12)

| # | Question, short | Verdict | Proxy or what exists |
|---|---|---|---|
| 1 | Spoken feedback, apart from names in the tree and focus | blocked | Names and focus have automated tests. Speech needs a person with a screen reader (manuscript limitation 24) |
| 2 | Discovery and appraisal before acceptance (MG-314) | blocked | MG-314's scripted journeys record which targets the window offers and predict times. They do not show that a person finds them |
| 3 | Live gesture control against replayed gestures | blocked | Mock tests only (MG-521); MG-1818 (pending) aligns takes |
| 4 | Can a musician find a rejected candidate by its label? (MG-310) | blocked | Not run: are the labels in `studio proposals list` and `studio history list` unique? A program can count that |
| 5 | Performer intent beside a passage | blocked | none |
| 6 | The observed workflow on the target platform | answered in part | RP-760: 11 of 13 command-line checks right. Windows on screen were not observed |
| 7 | Rebuild a rejected generation from the kept diagnostics | blocked | RP-342: 304 failed cells failed again in the same way; the coded repair step cured 28 of 222. Whether a person can explain it is open |
| 8 | Intended edit, apart from the musician's understanding | blocked | The edit side: RP-397, 0 of 695 accepted edits changed anything outside their place |
| 9 | Intended scope against actual edits, with effort | answered for scope | RP-397, and my recount above (ran). Effort stays blocked |
| 10 | RS-071: keep an imperfect fragment | answered | RP-760. Two faults stay: one version instead of five for a one-bar bass; a version cannot be accepted while a plan is attached (MG-4112) |
| 11 | RS-073: is the scope visible at every level? | engineering | MG-596 (pass), MG-2584 (pending) |
| 12 | Scheduled MIDI output and DAW timing (MG-523) | engineering | Mock timing only. MG-2926 (pending) asks for a comparison on a real device |

Count: answered 5 (381-9, 381-10, 382-6, 382-9, 382-10), engineering 3 (381-8, 382-11, 382-12), blocked 23.

**Two questions a program could answer that nobody has asked yet.** They need the product, so not today. (a) Does any other edit kind
wrongly refuse when the lock is on another part? RP-397 tested only `auto revise` that way; 20 kinds are left. (b) Are the labels of kept and rejected
candidates unique (382-4)? Take (a) first: its answer would change limitation 6 of the technical report.

## RP-786: the eight features of RP-651

The source of all eight is an inference by Codex over `redteam-register.json`. That file holds titles, counts and file names (read). I searched 157 review and red-team files for
an ask to the product and found 0 (ran). **Verdict for all eight: no ask found.** Nothing goes to engineering from here. What covers them:

| # | Feature | Covered by |
|---|---|---|
| 1 | A composer supplies a phrase as anchor | MG-443 (pass); RP-760 saw it work |
| 2 | Phrase length and tension, checked on the notes | MG-224, MG-673, MG-1054 (pass); MG-2031 (pending) |
| 3 | One role against several at equal effort; edit location named | RP-331 (pending); MG-881, MG-682 (pass) |
| 4 | Three-way comparison and recovery preview | MG-834, MG-385, MG-2169 (pass); MG-2937, MG-2455 (pending). Moved annotations told from lost notes: no id found |
| 5 | Route and sent fields; asked and observed model | MG-170, MG-494 (pass); MG-3995, MG-1769 (pending). Nearest to an ask: the C11 reviewers note that nothing compares the two models |
| 6 | Alternatives; intended nonchord tones | MG-2049, MG-2165, MG-4214 (pending) |
| 7 | Groove advice by style; album transitions | RP-538, MG-2290, MG-1943, MG-3881, MG-2292 (pending); MG-2204, MG-3107, MG-1986 (pass) |
| 8 | Similarity shows the matched span | MG-669, MG-3806 (pass); labels for replay: MG-3361 (pending) |

## RP-786: the seven gaps of RP-645 and the two studies of RP-488

| Gap | Ruling |
|---|---|
| CS-3: same repair for both arms; form and decoding fixed in advance | The first half is in `candidate-studies.md` ("Equal repair allowance (1)"). The second is not. The study is off (2026-12-09). Text for a restart: "The note format and any decoding constraint of the direct-notes arm are fixed before the first call and are the same for every brief." |
| Blocked-roles arm with declared resources | Held by RP-331 (its finding i41023) |
| How much the plan matters | Done: RP-355 |
| 125 review entries with no link; open link verdicts | Closed. My script read 124 of the 125 lines (ran): 50 are contrary entries of the same reason, 26 are links of another reason, 11 are closest or contrary work elsewhere, 25 are only screened, 12 are only in review files. A review may judge a work that never became a link. The three open verdicts are filled: C01-R2 supports, C04-R3 partial, C05-R4 partial, none counted |
| MusiChat in Table 1 and Appendix D | Declined for the table, already in the text: technical report, related work, "not counted among the sixteen", with its results, and in the reference list. It is still a preprint. A row would change the count of sixteen |
| Audio and seam sources in the engineering register | Open, engineering's file. Checked 652 sources (ran): no source on section boundaries in the sense of the seam metrics; for loudness S540 and S883. The texts named by the metric cards (Dai 2020 and 2022, van Kranenburg 2020) are in the paper's `sources.csv`. Peeters 2011 and Bello 2005 are in neither. The metrics are marked "diagnostic, not quality", so nothing depends on it. P3 |
| Tempo sources for trap, pop, rock and R&B | Open, held by RP-538. The register has one trap source, a university blog (S1254), and no title about tempo in the other three |

| Study | Ruling |
|---|---|
| Effect in real runs (c195) | Not opened. It needs paid runs with and without the feature, and the owner rejected a second paid study (2026-12-09). Its place is `candidate-studies.md` |
| Provider comparison by argument node, C11 (c125) | Not opened, same reason. A comparison of providers would also need equal limits for each |

The third row of that group, completion beside protection, is in RP-406 and is partly answered by RP-397, RP-543 and RP-679.

## RP-787: the ten asks of RP-701

The latest draft is `agents-1210b/b105/part-1-design-v7.1.md`: not locked, not registered, the study is parked. RP-190 is where a restart
begins. It should name this list. Several asks come from the older study of edits (`rev14-new-study-protocol-draft.md`); version 7.1 compares whole new songs.
I read the engineering side on main at c5a5429958.

| # | Ask | Where it stands |
|---|---|---|
| 1 | Tempo rounding confirmed | **Done.** The program rounds 60,000,000 / BPM to the nearest microsecond (`src/core/time.cpp:21`). Version 7.1, section 6.1, row Q4, uses the same |
| 2 | A line with no offset is unreadable, not a crash | **Built.** `scripts/experiments/study400/extract_profile.py`, with tests. Tests read, not run |
| 3 | Diagnostic rows name unit, attempts and attempts affected | **Built.** `tools/evidence/kit/promote/regress.cpp`, specs/1046 |
| 4 | Fixture [2,2,2] for the two readings of hook repetition | **Built.** `tests/core_standalone/hook_checks_check.cpp:174`, MG-1056 (pass) |
| 5 | Role list of the engine register against the presets | **No id found.** Engineering item below |
| 6 | Every free weight of the grammar fixed by a rule; dev seed from a hash | **Weights: text A.** Seed: already met in another way: version 7.1 uses 32 random bytes held by the PM. Do not add the hash |
| 7 | Check the drand signature offline | **No place.** Version 7.1 uses no public beacon. If one comes back: text B |
| 8 | T3 reports only the discordant count and the pair count | **No place.** T3 is a trigger of the older study and its note is sealed; version 7.1 has no such pairs. MG-1102 replaced it |
| 9 | A free stratum with local Qwen | **Text C.** Version 7.1 says it is not part of the design unless the owner restores it. The ledger records that the owner did so on 2026-12-12 |
| 10 | Chord-only edits, with an independent chord labeller | **Labeller: MG-3451 (pending). Edit kind: text D**, in the older study only. Version 7.1 has no edit briefs |

**Text A**, version 7.1, section 3.1, after the point "Grammar writer = research":

```text
- **Free weights.** Every weight the grammar leaves open is fixed by one rule before H1: each entry of a closed list is
  equally likely, and a number is drawn evenly from its stated range. No weight is set by hand. The grammar file lists
  every weight, so its sha256 covers them.
```

**Text B**, only if a public beacon is used again, beside its value:

```text
- The evidence tool checks the beacon's signature offline, against the public key written in the lock block. A value that
  fails the check is not used.
```

**Text C**, version 7.1, item L1, in place of its last sentence:

```text
  A free side table with a local Qwen model is run beside the study (owner, 2026-12-12). It is exploratory, costs 0 USD,
  is labelled on its own, has no test, and is outside H1, the primary analysis and the 400 USD. It is never pooled
  with the paid arms.
```

**Text D**, `rev14-new-study-protocol-draft.md`, brief part 3 and the strata of section 8, if the study of edits restarts:

```text
A fourth scope kind, "chords only", is added as a quarter of the briefs (owner, 2026-12-12; it replaces "no chord-only
kind" of O11). It is used only when the independent chord labeller (MG-3451) has passed its own test on songs with known
chords. Without that pass the kind is left out and the three other kinds return to equal thirds.
```

**Engineering item, ready to send (ask 5).** *Finding:* some presets give a part an engine whose own role list does not name that part. *Evidence
(static read by my own parser, a lower count):* at least 26 of 230 preset rows, in 23 of 59 presets; the role lists of only 66 engines could be parsed.
Examples: ambient, Bass with `drone_fifths` (Pad only); rnb, Strings with `pad_voice_led` (Pad only). The recipe check `recipe.role_pairing` (`recipes.cpp:428`)
would refuse the same pair. *Change:* widen the role lists, or record each such pair as meant. Do not change presets silently: saved songs would
change. *Test:* every preset row is either in the engine's role list or in the recorded list; plant one bad pair. *Place:* P3.

## RP-788: the six rows

`screening.csv` is built from the files in `evidence/literature/`, so the change belongs there. Old lines: `screening-C02.csv` 42,
`screening-C12.csv` 43 and 44, `screening-C17.csv` 29, 30 and 31. A script wrote the new rows and read them back as valid (ran). In this order:

```text
doi:10.1038/s41598-026-46750-0,Enhancing long-term structure in symbolic music generation via a cascaded Skeleton-to-texture framework,2026,full_text,include,"RP-042: full text read later (see the full_text row of this file, which holds the finding); partial link, not counted (review-round3-C02)",C02-R1
url:https://www.researchsquare.com/article/rs-10730245/v1,Did it happen? Counterfactual evaluation of LLM agent recovery from ambiguous tool outcomes (Sun 2026),2026,full_text,include,"RP-084 round-3: lead cited in Exactly-Once Sec 1-2; Research Square preprint, read in full 2026-12-12 (RP-542), not counted. Correction: about half is the success score, not the retry rate; with advice only the main model retried almost every time (Sun Table 4). Supports the uncertainty after a failure; qualifies never resending",C12-R3
url:https://github.com/gssanjana4/idempotencybench,"Do LLM agents act exactly once? Measuring idempotency violations under retries (IdempotencyBench, Gopnal Swamy 2026)",2026,full_text,include,"RP-084 round-3: lead cited in Exactly-Once Sec 1-2 and Sec 6; main text of the current paper (doi:10.5281/zenodo.24165778) read 2026-12-12 (RP-542), appendices not read, not counted. It now tests six real models, not only scripted agents; the July 2026 version is superseded and one of its results was corrected",C12-R3
arxiv:2506.23094,TOMI: Transforming and Organizing Music Ideas for Multi-Track Compositions with Full-Song Structure,2025,full_text,contrary,"RP-102 later: read in full; contrary entry of C17-R1, indirect, reviewed (review-round5-C17): every arm had the same user-given section sequence, so plan against no plan was not tested",C17-R1
doi:10.1109/icmew68306.2025.11152218,"M6(GPT)3: Generating Multitrack Modifiable Multi-Minute MIDI Music from Text using Genetic Algorithms, Probabilistic Methods and GPT Models in any Progression and Time Signature",2025,full_text,include,"RP-102 later: read in full (see the full_text row of this file, which holds the finding); partial link, not counted; reviewed (review-round5-C17)",C17-R1
doi:10.1109/icassp49357.2023.10095098,Compose & Embellish: Well-Structured Piano Performance Generation via A Two-Stage Approach,2023,full_text,exclude,"RP-102: read in full and counted for C02-R1 (C02 screening row); no link to C17-R1: its upper layer is a generated lead sheet, not a section plan",C17-R1
```

| Work | Why this verdict (read) |
|---|---|
| Skeleton-to-texture | A later row of the same file already says full text, include. A partial link, not counted |
| Sun 2026 | Read in full (RP-542). A preprint. It supports that the caller cannot know the state, and it limits "never resend" |
| IdempotencyBench | Main text read (RP-542), appendices not. The same two sides |
| TOMI | A reviewed **contrary** entry of C17-R1 |
| M6(GPT)3 | A later row of the same file already says full text, include. Partial, not counted, reviewed |
| Compose & Embellish | Counted for C02-R1. It has no link to C17-R1, so it is excluded for that reason only |

After the change two works have two "include" rows in one file. Count works and reasons, not rows. Two older rows also say "awaiting re-review"
for M6(GPT)3 and for Guo and Herremans; the review of M6(GPT)3 is done (review-round5-C17). No count of links changes.

## Check of the method

Eight of the 64 verdicts were drawn with seed 1223. For each I looked for the opposite. None was overturned.

| Verdict | Opposite looked for | Found |
|---|---|---|
| 787, ask 9: not in version 7.1 | Any Qwen arm in the draft | Only item L1. Stands |
| 787, ask 6: weights not in version 7.1 | "weight", "uniform" in the draft | One line, about another subject. Stands |
| Feature 2: no ask | Phrase length or tension asked for in reviews | None. Stands |
| Feature 6: no ask | Alternatives or nonchord tones asked for in reviews | None. Stands |
| 382-12: engineering | A timing test on a real device | None, but MG-2926 (pending) asks for it. Stands; **id added** |
| 381-4: blocked | A musician floor in a page or in E11 | None. Stands |
| 382-2: blocked | Observed discovery in MG-314 or the usability pages | A scripted measure of which targets can be found exists (MG-314 specification), without participants. Stands; **proxy added** |
| 488, real runs: not opened | A paid run with and without the feature | The three later tool studies (T1, RR-1, P3) compare tools with direct writing. They answer it for tools only. Stands, narrower |

Two mistakes of my own that a later look corrected: my first pairs called false refusals unmeasured until RP-397, but E06 had measured one case; and `auto revise` is
already repaired.

## Not checked

- Nothing was run with the product. Every engineering id's state is the ledger's word on main at c5a5429958.
- "No id found" and "no ask found" rest on word searches; other words could hide one.
- The owner's decision text of 2026-12-12 is quoted only as the research ledger gives it. The owner's folder and the owner's song ledger were not opened. Whether
  the song ledger may serve as evidence is for the owner.
- No public paper was looked up; all six works had been read before.

## Proposed outcome lines

- **RP-786 (done):** "Every follow-up has a verdict: 31 questions (5 answered, 3 engineering, 23 blocked), 8 features with no ask found, 7 gaps (2 stay open: source
  register, RP-538), 2 studies not opened. Page: named-follow-ups.md."
- **RP-787 (done once RP-190 names the list and ask 5 has an engineering id):** "4 built or in the draft, 3 with ready text, 1 for engineering, 2 without a place in version 7.1."
- **RP-788 (done once the six rows are applied):** "All six works were read; new rows are ready."
- **New, P2:** "Does any edit kind wrongly refuse when the lock is on another part?" 20 kinds, 28 songs, lock on another part in other bars; pass is accepted with
  the locked part unchanged; planted fault: the lock on the edited place.

## Second reading by the research lead (2026-12-23, 08:27 EST)

- **Repeated:** `cells.py` gave the same counts (394 cells, 0 changed, 189 that could have changed; the planted fault changed exactly those 189).
- **Applied:** the five pairs and the six rows. RP-190 names the ten asks; the draft of the study itself is not changed, because the study is parked.
- **Not repeated:** the 64 verdicts, the count of 26 preset rows.
- RP-790 is new: 20 kinds of edit with a lock on another part.

Ask 5 has a reserved engineering id: MG-4383 (preset engines fit their parts).
