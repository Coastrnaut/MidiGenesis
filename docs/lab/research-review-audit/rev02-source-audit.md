# REV-02: source-level audit of every counted evidence link

Research lead, 2026-12-07. Register item REV-02 of the advisory review [../research-review.md](../research-review.md) (sections 3, 8, 10.4 and 10.5). Builds on REV-01 ([rev01-archive-reconciliation.md](rev01-archive-reconciliation.md)), which located the exact bytes of every counted link's source.

## What was done

Each of the 392 counted links in `docs/lab/paper/evidence-register.json` was checked against its source document at the cited location: the passage, its method (design, comparator, unit and n) and the source's own limitations. One audit agent per claim (20 agents) worked from one written brief, offline, read-only, on the REV-01 source bytes. For every link it recorded:
- the pages read;
- whether the locator and the numbers are right;
- a finding verdict and an entailment verdict;
- an independent directness rating;
- limitations the register leaves out.

It also recorded whether each of the reviewer's section-3 objections for that claim is confirmed.

The research lead then checked one verdict per claim at the source. The checked links are listed below. All 20 checks agreed with the auditor.

Files:
- [rev02-link-verdicts.csv](rev02-link-verdicts.csv): one row per counted link, with the agent's verdicts, the narrower wording the source supports, missed limitations and a note of at most 80 words. Quotes are at most 14 words.
- rev01-link-ledger.csv (research/paper:docs/lab/research-review-audit/rev01-link-ledger.csv): the `full_text_read` column now records the pages read for every link.

Limits of this audit:
- One AI auditor read each link, with one lead spot-check per claim. This is not an independent double reading, and not a human expert review.
- Verdicts judge the link against its source. They do not judge whether the paper's argument as a whole holds; that is REV-05 and REV-08.
- An auditor skipped a passage in two places: Sturm Sec 5 (C18), and Agnew's appendix and Ritchie's full criteria (C19). Those links rest on the pages that were read.

## Results

| Measure | Count of 392 |
|---|---|
| Finding accurate | 357 |
| Finding accurate but overstated (the source says it more narrowly or with conditions) | 35 |
| Finding inaccurate, not found or unreadable | 0 |
| Supports its reason | 134 |
| Supports its reason only in narrower wording | 258 |
| Does not support its reason | 0 |
| Locator partly wrong (page off by one, wrong subsection or table) | 30 |
| A number wrong | 2 (links 257, 352) |
| Directness rating changed from the register's | 50 (nearly all direct → indirect) |
| Rated direct after audit | 196 |

No reason loses all of its support. The main finding is breadth of overstatement: two thirds of the links support their reason only in a narrower form than the register or outline states, and 35 findings drop a qualifier the source states.

### Per claim

| Claim | Links | Accurate | Overstated | Supports | Narrowly | Locator off | Number wrong | Directness changed | Reviewer objections (confirmed / partly / not) |
|---|---|---|---|---|---|---|---|---|---|
| C01 | 19 | 17 | 2 | 2 | 17 | 1 | 0 | 3 | 7 / 2 / 1 |
| C02 | 20 | 20 | 0 | 6 | 14 | 1 | 0 | 1 | 6 / 0 / 1 |
| C03 | 21 | 20 | 1 | 5 | 16 | 3 | 0 | 5 | 4 / 1 / 0 |
| C04 | 22 | 21 | 1 | 13 | 9 | 2 | 0 | 1 | 5 / 1 / 0 |
| C05 | 16 | 16 | 0 | 2 | 14 | 1 | 0 | 1 | 4 / 2 / 0 |
| C06 | 22 | 21 | 1 | 5 | 17 | 1 | 0 | 3 | 6 / 0 / 0 |
| C07 | 16 | 16 | 0 | 11 | 5 | 1 | 0 | 0 | 2 / 3 / 0 |
| C08 | 15 | 14 | 1 | 6 | 9 | 1 | 0 | 0 | 3 / 1 / 1 |
| C09 | 15 | 13 | 2 | 5 | 10 | 1 | 0 | 2 | 4 / 1 / 0 |
| C10 | 24 | 20 | 4 | 2 | 22 | 3 | 0 | 4 | 5 / 0 / 0 |
| C11 | 19 | 17 | 2 | 12 | 7 | 1 | 1 | 4 | 3 / 1 / 0 |
| C12 | 29 | 27 | 2 | 2 | 27 | 3 | 0 | 6 | 4 / 0 / 0 |
| C13 | 29 | 26 | 3 | 12 | 17 | 2 | 0 | 3 | 3 / 1 / 0 |
| C14 | 15 | 12 | 3 | 4 | 11 | 5 | 0 | 9 | 4 / 0 / 1 |
| C15 | 17 | 14 | 3 | 4 | 13 | 1 | 1 | 3 | 4 / 1 / 0 |
| C16 | 18 | 17 | 1 | 11 | 7 | 1 | 0 | 0 | 3 / 1 / 0 |
| C17 | 18 | 18 | 0 | 4 | 14 | 1 | 0 | 2 | 4 / 1 / 0 |
| C18 | 17 | 13 | 4 | 6 | 11 | 0 | 0 | 0 | 4 / 1 / 0 |
| C19 | 17 | 15 | 2 | 8 | 9 | 1 | 0 | 2 | 5 / 0 / 0 |
| C20 | 23 | 20 | 3 | 14 | 9 | 0 | 0 | 1 | 5 / 0 / 0 |

The reviewer's section-3 objections: 85 confirmed, 17 partly confirmed, 4 not confirmed. Where an objection was only partly confirmed, the usual reason is that it concerns the MidiGenesis study design (E17 scope, E31 arms, X7), which no external source can check.

### The 35 overstated findings

Each needs its finding narrowed in the register. The CSV gives the narrower wording.

| Link | Claim | Source | What the finding drops |
|---|---|---|---|
| 1 | C01-R1 | FIGARO | "adhere closely" omits the weak chord F1 (0.56-0.59) |
| 4 | C01-R1 | 2607.11334 | the schedule-relaxed qualifier (strict 7.9% to 35.4%) |
| 50 | C03-R1 | Herremans 2017 | "admits any type of constraint" is said of one VNS system, not of metaheuristics in general |
| 89 | C04-R3 | CriticGPT | teams are not more comprehensive than the model alone (Fig. 6) |
| 121 | C06-R1 | Self-Debug | richer feedback does not help monotonically (UT+Trace < UT+Expl on TransCoder) |
| 188 | C08-R4 | Hajic | the ceiling and the normalised correlations |
| 201 | C09-R2 | SHARP | restores per-pattern code within an unsaved session only |
| 205 | C09-R3 | MOODS | the base version can be changed by Flush |
| 223 | C10-R2 | Wu (IMC) | the 9.1% figure is in Sec 4.2.2; the paper's hedges |
| 225 | C10-R2 | Wang (mental health) | the validation checks overall disclosure volume only |
| 227 | C10-R3 | Greshake | channels "could be exploited"; exfiltration shown in one case |
| 232 | C10-R3 | IsolateGPT | blocking depends on users refusing warned permission dialogs; benchmark attack success is reported (20.2%) |
| 253 | C11-R2 | Abraham and Bucknall | Anthropic's M1 is "partial"; dateless identifiers since Claude 4.6 are fixed |
| 257 | C11-R3 | Lumer | 41-80% is best mode only; the range is 27.8-81.4% |
| 270 | C12-R1 | OverThink | 13x/46x/12x are per-model peaks, from Table 9, not Table 6 |
| 271 | C12-R1 | CoIn | 94.7% is "up to"; 40.1% in a harder setting |
| 303 | C13-R1 | Urbano 2013 | the same section reports clear correlations too |
| 304 | C13-R1 | SFS | "opposite" ranking: only the flat model swaps |
| 324 | C13-R4 | Madaan | seed SD 1-2 is the maximum; most are under 1 (median about 0.57) |
| 336 | C14-R2 | Freitas | a proposed listening choice, stated as done |
| 343 | C14-R3 | QDAIF | the "authors conclude" sentence is not in the paper |
| 350 | C14-R4 | Bussemaker | "prediction performed best" holds for two predictors, not the class |
| 352 | C15-R1 | Yeh | wrong n: metrics on the 923-piece test split, listening on 100 melodies |
| 359 | C15-R2 | MeloForm | 97.79% belongs to the expert system plus Transformer |
| 360 | C15-R2 | SIARCT | the numbers cover exact repeated sections; transformed themes are case studies only |
| 389 | C16-R4 | Gouyon and Dixon | the tempo ranges are prescribed by dance books; 54 of 698 excerpts fall outside them |
| 423 | C18-R1 | Kell | measured between 2-minute excerpts; no same-artist baseline |
| 429 | C18-R2 | Krause | F about 0.8 is a same-score split; across operas F is 0.10-0.15 |
| 430 | C18-R2 | Janssen | ground truth is near-identical occurrences, with the threshold chosen on the annotations |
| 434 | C18-R3 | Bittner | the pilot used acoustic vectors only |
| 443 | C19-R1 | Missier | needs two similar traces; no formal guarantee |
| 445 | C19-R1 | Souza | overhead measured on 8 workflows and 48 GPUs, not the 393-node cluster; pp. 14-15 |
| 473 | C20-R2 | mir_eval | most metrics agreed; removal is argued, not tested |
| 486 | C20-R4 | Raji | SMACTR is not explicitly built on traceability |
| 491 | C20-R4 | Boutard | "misses much of it" quantifies what the source leaves unquantified |

### Reasons whose wording must narrow

None of these reasons lacks support, but each states more than its links carry:
- **C01-R1**: rests on two confounded preprint comparisons plus indirect trained-generator evidence.
- **C02-R2 and R3**: "by construction" and the closure step overstate their sources.
- **C03-R4**: no counted link supports its first half (replay from a recorded plan and seed; hosted-LLM variance at temperature 0 and across GPU setups). Link evidence that exists under C11 or C20 must be linked here, or the clause removed.
- **C03-R2 and R3**: support only directional shifts on small samples, and only monophonic ABC.
- **C04-R1 and R2**: the music support is ComposerX alone; none of the gains is matched for tokens.
- **C05-R2**: none of its three links isolates the "a malformed edit fails visibly" mechanism.
- **C06-R2 and R3**: no link tests a location supplied by a sound check, and two links are capped at 3-4 rounds.
- **C07-R3**: support is by analogy only (database and groupware locks).
- **C08-R3**: holds for one tokenization (Suzuki misses 12.53% of notes).
- **C09-R2 and R3**: music support is effectively one design (MOODS); SHARP is indirect.
- **C10-R1**: no source measures network traffic.
- **C10-R3**: one test at the destination level.
- **C10-R4**: prevalence evidence is indirect only.
- **C11-R2**: separate convenience aliases from fixed dateless identifiers.
- **C11-R3**: the latency clause rests on one preprint.
- **C12-R2**: no direct link, and its sources argue against static per-client limits.
- **C12-R3**: no source on resending LLM API requests.
- **C13-R4**: say "seed SDs up to about 2 points on small benchmarks (mostly under 1)".
- **C14-R2 to R4**: R4's optimizer links are surrogate-specific; R3 measures diversity only in the optimized descriptor; R2 supports only its mathematical clause.
- **C15-R2**: plain theme conditioning did worse than the unconditioned baseline.
- **C15-R4**: enforceability rests on DeepBach alone.
- **C16-R2**: no link relates two generated parts.
- **C16-R4**: 4 of its 6 links are indirect audio corpora.
- **C17-R1**: "needs a coordinating mechanism" is inference.
- **C17-R3**: the evidence that seams fit is mixed.
- **C17-R4**: tension and length are separate only by construction.
- **C18-R2**: say "near-identical recurrence within known tune families".
- **C18-R4**: Batlle-Roca's 5-10% is a group-level floor.
- **C19-R1**: three indirect scientific-workflow links.
- **C19-R4**: Madison shows a monotonic rise, not an inverted U; Albury found no relation between computed novelty and liking.
- **C20-R2**: removal is argued, not tested.
- **C20-R4**: only Pineau shows outsiders inspecting artifacts.

### Lead spot-checks (one per claim, all agreed)

| Claim | Link | Checked at source |
|---|---|---|
| C01 | 1 FIGARO | chord F1 0.561/0.593 (Table 3a) |
| C02 | 36 Naruse | section headings at the corrected place (full locator not re-derived) |
| C03 | 50 Herremans | "any type of constraint" said of one cited system (p. 10) |
| C04 | Olausson | 33.30%/52.60% under Sec 4.3, not 4.2 |
| C05 | 98 ReAct | 56% vs 0% hallucination (Table 2) |
| C06 | 121 Self-Debug | TransCoder UT+Expl 92.5 vs UT+Trace 87.9 (Codex), 90.4 vs 89.5 (GPT-4) |
| C07 | 154 Gray | the section begins on TR p. 8 |
| C08 | Suzuki | 12.53% of notes missed |
| C09 | 201 SHARP | Sec 4.2-4.3 and safe-point backtracking (p. 6) |
| C10 | 232 IsolateGPT | 20.2% benchmark attack success; dialogs for 7.6% of attacks; user fatigue discussed |
| C11 | 257 Lumer | strategy range 27.8-81.4% |
| C12 | 271 CoIn | "up to 94.7%"; 40.1% in the harder setting |
| C13 | 324 Madaan | COPA SD 2.15, CI 8.30 |
| C14 | 350 Bussemaker | p. 7 ranking-based selection sentence |
| C15 | 359 MeloForm | 97.79% credited to MeloForm as a whole |
| C16 | 384 | unconditional baseline 0.0821 |
| C17 | 402 Aria | Sec 2.1 on p. 2 |
| C18 | 429 Krause | opera split F 0.10-0.15 |
| C19 | 445 Souza | 8 workflows and 48 GPUs (p. 14); 0.67% (p. 15) |
| C20 | 473 mir_eval | "substantial differences" sentence (Sec 5) |

## What follows

1. **Register corrections (done, 2026-12-07).**
   - Five fixer agents applied the corrections to `docs/lab/paper/evidence/literature/C01.json` to `C20.json`, logging each change in the claim's `wording_log` and in `rev02-fixes-C01.md` to `rev02-fixes-C20.md`:
     - narrowed findings, entailments and locators;
     - the two corrected numbers;
     - the missed limitations and contrary results;
     - the directness changes.
   - The lead made two corrections by hand: link 116's stale directness sentence, and link 213's counterevidence, which miscast the paper.
   - Nine entailments (links 180, 181, 184, 216, 217, 230, 233, 280, 296) already stated the narrowing their audit note asks for, so they stay as written. Link 50's locator stays, because the note confirms its pages; its overstatement was fixed in the finding. Each is recorded with its reason under `exemptions` in the review round.
   - `docs/lab/paper/evidence/literature/review-round17-rev02.json` records the REV-02 verdicts for all 392 links. It was written only after a check that every flagged link's wording had changed or is an exemption. The verdict `supports` applies to the wording as narrowed.
   - Regenerated with `tools/integrate.py`:
     - the counted set is unchanged (392 links), and all 80 reasons still have at least two counted links;
     - indirect counted links rose from 179 to 196.
   - Eight reasons now have no direct counted link: C03-R4, C07-R3, C09-R1, C09-R4, C12-R2, C12-R3, C18-R3 and C19-R1. Thirteen have exactly one. The reason wording step must say so.
2. **Reason and claim wording** (REV-05, REV-08, REV-09): narrow the reasons listed above, starting with those eight, or add genuine sources where a gap is real. No padding. Each fixes file lists its claim's narrowings under "Reason wording for the lead".
3. **Engineering: no new tasks.** All three gaps were checked against main:
   - C12-R3 (Qt resending a POST on HTTP/1.1): fixed after the pin at 185e8261b and recorded in manuscript Table A1 and `docs/lab/round6/paper-code-mismatches.md` item 26.
   - C10-R1 (traffic): covered by the registered E15 canary egress experiment (MG-779, after MG-769). OS packet capture stays an optional owner step.
   - C03-R4 (replay): a research wording fix, citing the existing determinism tests (`cli.mgl_compile_deterministic_midi`, `core.regression_library`).
4. **REV-17**: after the text changes, rerun the citation, locator and number checks. The original objection and its actual disposition are kept.
