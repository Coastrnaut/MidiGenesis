# R08 prep: P02 literature and bounded novelty for the 400 USD study

Status: PREP DRAFT, research, 2026-12-09. It prepares readiness item R08
([study400-readiness.md](study400-readiness.md), row R08; master plan gate P02) before the owner picks the design.
It is not the protocol section. Nothing here is registered. No RC1 outcome was read to write it. The claim JSONs and
the registers were not edited.

## 1. What is being compared

Both candidate designs ask the same two questions
([../paper/candidate-studies.md](../paper/candidate-studies.md); [rev14-candidate-studies.md](rev14-candidate-studies.md)):

- **Q1.** Does a structured, lock-preserving AI editing route (role plans, workspace locks, validators) keep
  user-locked musical material better than a generalist one-shot route, at matched budget?
- **Q2.** Do independent oracles confirm the product's own measures (P, D_lock, E, scope checks)?

The two designs:

- **D1 (REV-14, CS-1 with CS-2).** Arm S: a scoped plan, locks enforced in the workspace, refusal on locked material,
  at most 1 repair. Arm W: a whole-song plan told to "keep everything else the same", no locks. Optional S-nolock
  (scope told, locks off). Controls R0 and E0 offline. Endpoints P (locked-material preservation) and E (edits to an
  acceptable export), on realised notes, by an independent oracle. Owner question 2 is open: W may be a one-shot plan
  or the multi-role `aisong` route.
- **D2 (Round 8 master plan 7.3).** Arm B: native basic lock-and-replace. Arm C: the same generator with exact locks
  and scope plus declared context (adjacent notes, motif, other roles' onsets). Arm A: unrestricted whole-song
  technical control. Optional arm D: an AI contextual planner under the same protections. The primary is chosen after
  the free A5 pilot (edit success, a boundary/continuity measure, or blinded keep/edit preference).

## 2. How the search was done

- Date: 2026-12-09. Sources: OpenAlex `search` (bearer key from the user config), Crossref `query.bibliographic`,
  the arXiv API. No Semantic Scholar. No PDFs downloaded.
- Queries used topic words only (list in section 7). 63 queries, about 700 hits, screened by title.
- Each kept work was checked against its own record: arXiv works by an `id_list` call (title, authors, dates,
  comment, abstract); DOI works by the OpenAlex work record and the Crossref record (title, venue, type, date).
- The register check matched DOI, arXiv id or normalised title against `docs/lab/paper/sources.json` (707 works).
  Works found there are marked **in register**. For them this file adds only a closeness reading; it does not change
  their register verdicts.
- **Limit.** New works were read at record and abstract level only. Register works were read as recorded in the
  register and in [../paper/novelty-matrix.md](../paper/novelty-matrix.md) (SeraEdit, IteraSong, StruSpec and others
  were read in full there). Before P06 cites a new work, it needs a full read and a register entry (R08 acceptance:
  "citing only register entries").

## 3. Works found, by topic

Columns: identity; record check; what it tested; closeness to D1 and D2 (high, medium, low); whether it narrows a
novelty claim.

### 3.1 LLM symbolic-music editing with constraints

| Work | Identity | Status | What it tested | D1 | D2 | Narrows? |
|---|---|---|---|---|---|---|
| SeraEdit (Gao) | doi:10.1016/j.softx.2026.103158 (SoftwareX, 2026) | in register (C07, C08) | Scoped ScorePatch transactions on MusicXML with a declared protected scope, deterministic validation and rollback. One DeepSeek model, 120 dev tasks: strict success Full Rewrite 72/110, Patch Only 65/110, Sera Full 63/110; Sera Full 0 of 73 scores with non-target changes but 34/110 wrong refusals. 180/180 constructed invalid patches rejected | **high** | high | **Yes, strongly.** It already compares a scoped, validated, protected route with a full-rewrite route on non-target change and success. The protection/completion trade-off is its stated finding |
| IteraSong (Lu et al.) | arXiv:2611.29225 (AAAI 2027 demo) | in register (C05, C07, C09) | Web DAW; one LLM maps requests to MCP editing primitives at global, track, section and bar/note scope over a persistent multitrack project; undo/redo. Demo, no controlled comparison | medium | high | Yes for the mechanism (scoped MCP edits over a persistent project). Not for a measured comparison |
| One-shot to incremental composition (Fernandes et al.) | arXiv:2609.34994 | in register (C01, C05, C06, C07) | Llama 3.1 8B with LoRA as an operator on persistent ABC; each operation states what it may change and must preserve; a checker admits outputs (29.37% to 99.37%; compliance 0.7205 to 0.9798). Adapted vs unadapted model, not route vs route | high | medium | Yes: "preserve" requirements checked by a symbolic checker on edits already exist |
| BeatEdit (Gu et al.) | doi:10.1145/3767308.3835589; arXiv:2607.11124 | in register (C06) | Trained edit-based generation (tagging, refinement, tag-then-fill) vs from-scratch autoregressive and diffusion | low | medium | Narrows "edit instead of regenerate" in general; not LLM, not locks |
| MusiChat (Liao et al.) | arXiv:2607.24873 | in register (C06, C07) | LLM plus symbolic engine; structure-preserving incremental edits instead of prompt-and-regenerate | medium | medium | Narrows the motivation; abstract shows no matched lock endpoint |
| Libretto (Xu) | arXiv:2606.22708 | in register (no claim link) | Agent-facing grammar and statistical axes for gap filling and self-revision | low | medium | Weakly |
| Not that Groove (Zhang) | arXiv:2505.08203 | **new** | Zero-shot LLM editing of drum grooves in a text grid; benchmark of thousands of grooves with instructions; automated symbolic unit tests of request constraints; eight LLMs, best 68%; listening tests said to agree with the unit tests | medium | medium | Yes for Q2: symbolic unit tests for LLM music edits, checked against musicians |
| SMEBENCH (Cervera et al.) | arXiv:2610.36715 | **new** | 3,600 paired MIDI-derived edits (source, instruction, target); scores source preservation and target agreement separately; six editing systems; metric choice can flip the ranking | medium | medium | Yes: preservation vs target agreement as separate endpoints already exists, for audio editing |
| MusicWeaver (Wang et al.) | arXiv:2509.21714 | **new** | Audio; typed plan-edit algebra proved to keep plan validity; inpainting that keeps audio outside the edited span exactly; edit-fidelity measures checked against human judgement | medium | medium | Yes: "provably local" edits with exact outside-span preservation exist (audio, trained model) |
| Steer-by-prior editing (Jonason et al.) | arXiv:2408.02434; doi:10.1007/978-3-032-25305-7_29 (CCIS 2026) | **new** | Superposed language model; constraints as priors at inference; editing of multi-instrument MIDI loops. Demonstration | low | medium | Weakly |
| AURA (Trinh et al.) | arXiv:2609.14344 | **new** | Conversational audio editing on a frozen MusicGen; edit correctness and content preservation | low | low | No (audio) |

### 3.2 Locked or protected regions in co-creative tools

| Work | Identity | Status | What it tested | D1 | D2 | Narrows? |
|---|---|---|---|---|---|---|
| Novice-AI co-creation (Louie et al.) | doi:10.1145/3313831.3376739 (CHI 2020) | in register (C04, C06) | Voice Lanes restrict generation to chosen voices; N=21 summative study on trust, control and ownership | low | medium | Narrows any claim that restricting AI to user-chosen parts is new; no preservation count |
| Composer's Assistant (Malandro) | doi:10.5281/zenodo.10265291 (arXiv:2301.12525) | in register (C07) | Multi-track MIDI infilling at track-measure level in REAPER | low | high | Yes for D2: mask-and-infill with the rest held fixed is the standard native baseline |
| Composer's Assistant 2 (Malandro) | arXiv:2407.14700 (ISMIR 2024) | **new** | Adds rhythm, density and pitch controls; objective metrics; listening study | low | high | As above, with finer controls |
| MIDI-GPT (Pasquier et al.) | doi:10.1609/aaai.v39i2.32138; arXiv:2501.17011 | **new** | Track- and bar-level infilling with attribute controls | low | high | As above |
| MMM-C evaluation (Tchemeube et al.) | doi:10.24963/ijcai.2023/640 | **new** (named in master 7.3 entry points, not in register) | Usability, UX and acceptance of MMM in Cubase; users report limited controllability | low | medium | Narrows user-study claims, not preservation |
| Anticipatory Music Transformer (Thickstun et al.) | arXiv:2306.08620 (TMLR) | **new** | Infilling with fixed control events kept as given (accompaniment) | low | medium | Narrows "fixed notes kept while the rest is generated" for trained models |
| Compose with Me / CMI (Hu et al.) | doi:10.1609/aaai.v39i2.32122 | **new** | Human-in-the-loop symbolic infilling of a masked segment | low | medium | Weakly |
| MIDI-RWKV (Zhou-Zheng, Pasquier) | arXiv:2506.13001 | **new** | Multi-track controllable infilling, style adaptation | low | medium | Weakly |
| SMER infilling controllability (Guo, Herremans) | doi:10.1109/access.2025.3554648 | in register (C17) | Bar-level tension and texture control in infilling vs MMM | low | medium | Weakly |
| Loop Copilot (Zhang et al.) | arXiv:2310.12404 | **new** | LLM routes requests to specialised models; a central attribute table keeps coherence over rounds; interviews | low | low | Weakly (attribute table, not note locks) |
| RevGuard (Chen et al.) | arXiv:2611.40161 (Findings of EACL 2027) | in register (C07) | LaTeX, not music. Version-bound edit contracts, independent LLM verifier, least privilege. 900-cell stress test: contracts committed 0 faults, unmanaged patching over 100 each, safe whole-file replacement under 5% task success | high (mechanism) | low | **Yes.** A transactional, scope-bound route vs whole-file replacement and unmanaged patching, with protection and utility separated, exists outside music |
| Music You Can Point At (Yang, Weinberg) | doi:10.1145/3806096.3844880 | **new** | Position paper on addressable music representations for iterative co-creation. No experiment | low | low | No |

### 3.3 Role decomposition vs a single generalist at matched compute

| Work | Identity | Status | What it tested | D1 | D2 | Narrows? |
|---|---|---|---|---|---|---|
| SAFEdit (Tarshish et al.) | arXiv:2604.25737 | in register (C04) | Instructed code editing: planner, minimal editor and test-running verifier vs a ReAct single agent on EditBench (445 items); 68.6% TSR | high (if W or S is multi-role) | medium | **Yes.** Role decomposition for editing that aims to reduce unintended changes is already tested (code) |
| At Equal Inference Cost (Dylan et al.) | arXiv:2609.04217 | **new** | Planner-executor-critic team vs single agent at a fixed number of model calls (ALFWorld, WebShop); no significant gain (0.769 vs 0.754, p = 0.80). The record's published date (2026-06-25) does not match the id's month; recheck before citing | medium | low | Yes for any role-vs-single claim at matched budget |
| Single-agent under equal thinking budgets (Tran, Kiela) | arXiv:2604.02460 | in register (C04, C11) | SAS matches or beats MAS on multi-hop reasoning when reasoning tokens are fixed | medium | low | Same |
| Rethinking multi-agent workflow (Xu et al.) | arXiv:2601.12307 | in register (C04) | A single agent simulating homogeneous workflows matches them on seven benchmarks | medium | low | Same |
| Scaling agent systems (Kim et al.) | arXiv:2512.08296 | in register (C04) | 260 configurations, compute standardised; centralised verification limits error spread | medium | low | Same; also supports "validators matter more than roles" |
| Agent architecture cost-success (Nandi et al.) | arXiv:2611.12953 | **new** | Four architectures, model and tools fixed, 13 SOPs; no separable best; coordinated arms cost 1.4-4.7x tokens | medium | low | Same |
| Single or multi? Why not both (Gao et al.) | arXiv:2505.18286 | in register (C04) | MAS benefit shrinks as models improve | low | low | Same |
| Code review: single agent is enough (Li et al.) | arXiv:2611.23283 | in register (C04) | SA comparable to MA for review and refinement | low | low | Same |
| Attention tax, handoff tax (Anchan, Sen) | arXiv:2610.06069 | **new** | Stylised model of when decomposition beats one agent; tested on ledger reconciliation | low | low | Gives a reason to expect no role effect on short edits |
| Budgeted multi-agent synergy (Liu et al.) | arXiv:2601.17311 | **new** | Theory of when teams beat the best single agent at equal budget | low | low | Same |
| ComposerX (Deng et al.); CoComposer (Xing et al.) | doi:10.5281/zenodo.14877425 / arXiv:2404.18081; arXiv:2509.00132 | in register (C03, C04) | Multi-agent music composition vs single agent; not editing, budgets not matched | medium | low | Narrows "roles in music" but not edit preservation |

### 3.4 Validator or oracle checking of LLM edits

| Work | Identity | Status | What it tested | D1 | D2 | Narrows? |
|---|---|---|---|---|---|---|
| StruSpec (Ding) | doi:10.31224/7995 (engrXiv preprint) | in register (C02, C05, C06) | LLM-written Strudel programs; executable contracts; deterministic subset checked against the official runtime, an independent semantics, generated oracles and metamorphic relations; localized counterexamples beat generic feedback in paired repair | medium | medium | **Yes for Q2.** An independent implementation used to check a music checker already exists, for generated programs |
| Twelve-tone generate-verify-repair (Dai et al.) | arXiv:2607.11334 | in register (C01, C02, C06) | Symbolic verifier around an LLM; constraint-checked delivery 13.3% to 48.1%, abstains otherwise | medium | low | Yes for validator-plus-repair in music |
| MusicConstraintBench (Liu, Tang) | arXiv:2609.23665 | in register (C01, C03, C05, C13) | Programmatic verifiers for 8 constraint families; all-constraints success collapses with count | low | low | Narrows "verifiable music constraints" |
| LLM-Modulo (Kambhampati et al.) | arXiv:2402.01817 (ICML 2024) | in register (C01, C04) | Position: LLM proposes, external verifiers check | low | low | General framing only |
| EvalGen (Shankar et al.) | doi:10.1145/3654777.3676450 (arXiv:2404.12272) | in register (C04, C05, C06) | Aligning LLM-made evaluators with human grades; criteria drift | low | low | Supports pre-fixing criteria before outputs |
| mir_eval (Raffel et al., ISMIR 2014) | url record in register | in register (C08, C20) | One transparent reference implementation of MIR metrics because implementations disagreed | low | low | Precedent for Q2's motive, not a product-vs-oracle check |
| VeriPlan (Lee et al.) | doi:10.1145/3706598.3714113 (CHI 2025) | **new** | Model checking of LLM plans for end users; n=12 | low | low | No |

### 3.5 Edit-preservation metrics

| Work | Identity | Status | What it tested | D1 | D2 | Narrows? |
|---|---|---|---|---|---|---|
| MuseCPEval (Vishe et al.) | arXiv:2512.14629 (ISMIR 2026) | **new** | "Music context preservation" metrics over four facet groups for music editing; objective validation and a human study | medium | high | **Yes.** A validated preservation metric family for music editing exists (audio editing systems) |
| SMEBENCH | arXiv:2610.36715 | **new** | See 3.1: separate preservation and target scores from paired targets | medium | medium | Yes |
| Minimal code edits (Zhu et al.) | doi:10.18653/2026.emnlp-main.2092 (arXiv:2609.04061) | in register (C06) | Over-editing with a known minimal patch; a preservation instruction cuts excess Levenshtein distance from 0.195 to 0.131 | high (S-nolock analogue) | low | Yes: "telling the model to preserve" is already measured (code) |
| Coding agents over-edit (Goel et al.) | arXiv:2611.34875 | **new** | Reverts each patch unit and reruns tests to decide if it was needed; 7,660 trajectories | low | low | Narrows "unneeded edit" metrics (code) |
| PAFT (Yang et al.) | arXiv:2604.03113 | **new** | Preservation-aware fine-tuning; average edit distance as a preservation measure | low | low | Weakly |
| DELEGATE-52 (Laban et al.) | arXiv:2604.15597 | in register (C05, C07) | 19 LLMs corrupt about 25% of document content over long delegated edits, music notation among 52 domains; tool use did not help | high (W's failure mode) | low | Yes: whole-document LLM edits that lose unrelated content are documented |
| Diffs vs whole files (Andrejev) | arXiv:2609.05779 | in register (C05) | Direct whole-file generation beat diff-based editing for small code models | medium | low | Contrary evidence: whole regeneration can win on task success |
| IsoDemand (Hao et al.) | doi:10.1109/access.2026.3758625 | **new** | Variation that preserves a performance-demand trajectory | low | low | No |

## 4. Closest works per design

**D1 (S scoped-with-locks vs W whole-song one-shot, plus S-nolock).**
1. **SeraEdit** (doi:10.1016/j.softx.2026.103158). Same contrast: scoped, protected, validated patches vs full
   rewrite, one live model, non-target change and success. It is closest by far. It reports the trade-off D1 expects
   (no non-target change, many wrong refusals). Gaps: MusicXML notation, one model alias, development tasks written
   by the author, protected scope per patch (no persistent locks), no independent oracle beyond its own detector, no
   matched budget, no S-nolock arm.
2. **RevGuard** (arXiv:2611.40161). Same mechanism class (version-bound scoped contracts vs whole-file replacement
   and unmanaged patching), protection and utility separated, paired cells. Not music.
3. **Minimal code edits** (arXiv:2609.04061). The S-nolock question in code: a preservation instruction alone reduces
   over-editing.
4. **One-shot to incremental composition** (arXiv:2609.34994) and **DELEGATE-52** (arXiv:2604.15597): checked
   preserve rules in symbolic music edits; documented loss of untouched content under whole-document LLM edits.
5. If W is the multi-role `aisong` route: **SAFEdit** (arXiv:2604.25737) and the matched-budget single-vs-multi
   studies (arXiv:2604.02460, arXiv:2609.04217, arXiv:2512.08296).

**D2 (B native lock-and-replace vs C contextual native, A whole-song control, optional D AI planner).**
1. **Composer's Assistant 1 and 2** (doi:10.5281/zenodo.10265291; arXiv:2407.14700) and **MIDI-GPT**
   (doi:10.1609/aaai.v39i2.32138): native track/bar infilling with the rest held fixed. B is close to these; C adds
   declared context. These narrow any "context-aware infilling" claim.
2. **MuseCPEval** (arXiv:2512.14629) and **SMEBENCH** (arXiv:2610.36715): validated preservation and continuity
   metrics for music editing. Closest to D2's option (2) primary.
3. **SeraEdit**: closest for arm D (AI planner under protections) and for A as a technical control.
4. **IteraSong** (arXiv:2611.29225): scoped MCP edits over a persistent multitrack project (D's interface), without
   a controlled comparison.
5. **Novice-AI co-creation** (doi:10.1145/3313831.3376739) and **MMM-C** (doi:10.24963/ijcai.2023/640): closest for
   option (3), owner or volunteer keep/edit judgement.

**Q2 (independent oracle confirms product measures), both designs.**
1. **StruSpec** (doi:10.31224/7995): the music checker is validated against an official runtime and an independent
   semantics. Closest.
2. **Not that Groove** (arXiv:2505.08203): symbolic unit tests for LLM music edits, checked against musicians.
3. **SMEBENCH** and **MuseCPEval**: metric validity checked against paired targets or humans; SMEBENCH shows that
   metric choice can flip rankings.
4. **mir_eval** (register): the motive (implementations disagree) without a product-vs-oracle protocol.

## 5. Bounded novelty statements

Wording follows novelty-matrix.md section 4: "not found among the works examined", never "first". Each statement
names its closest alternative. The statements describe the study design. They claim nothing about its results.

**D1 (CS-1, with CS-2).** Among the works examined (section 3; search of 2026-12-09), none compares, on fresh
withheld briefs and at a matched provider budget, a scoped LLM edit route with persistent workspace locks against a
one-shot whole-song LLM route and against the same scoped request with locks off, with preservation of locked notes
counted on realised MIDI note tuples by an oracle written separately from the product. The closest work is SeraEdit
(doi:10.1016/j.softx.2026.103158). It already compares scoped, protected, validated patches with a full rewrite on
non-target change and strict success, and reports the protection/completion trade-off. D1 therefore cannot claim the
scoped-vs-whole contrast, protected-scope validation or the trade-off as new. What remains is narrower: (a) the
lock-on vs lock-off ablation at an identical request template (closest: arXiv:2609.04061, a preservation instruction
in code, no enforcement arm); (b) an oracle-counted preservation endpoint on realised MIDI with a stated
product-oracle agreement rule; (c) fresh briefs written and sealed outside engineering, under a registered protocol.
If W is the multi-role `aisong` route, D1 also tests roles plus locks against a single plan, and arXiv:2604.25737
(SAFEdit) and the matched-budget studies (arXiv:2604.02460, arXiv:2609.04217) must be cited as prior and contrary
evidence. No role-decomposition novelty can be claimed.

**D2 (master 7.3, B vs C, optional D).** Among the works examined, none compares, on the same symbolic generator, a
basic lock-and-replace regeneration against a context-declared regeneration (adjacent notes, motif and other roles'
onsets) under identical exact locks, with a primary chosen from a free pilot before registration and measured by an
independent oracle on realised MIDI. The closest works are Composer's Assistant 2 (arXiv:2407.14700) and MIDI-GPT
(doi:10.1609/aaai.v39i2.32138), which infill masked tracks or bars with the rest held fixed and add controls, and
MuseCPEval (arXiv:2512.14629), which already defines and validates preservation metrics for music editing. D2 cannot
claim context-conditioned infilling, held-fixed regions or preservation metrics as new. What remains is the matched
B/C contrast on one native generator with exact locks, the native-vs-AI-planner step (arm D, closest: SeraEdit), and
the oracle-checked, prospectively chosen endpoint. A continuity endpoint should be checked against MuseCPEval and
SMEBENCH before it is defined, so it does not repeat or contradict them.

**Q2 (both designs).** Among the works examined, none checks a music product's own edit-preservation and
scope-check counts field by field against a separately written oracle, with hand-computed goldens, planted-error
mutation fixtures and a rule that reports "measurement not agreed" when they differ. Closest: StruSpec
(doi:10.31224/7995), which validates a music-program checker against an official runtime and an independent
semantics; Not that Groove (arXiv:2505.08203), which checks symbolic unit tests against musicians. Independent
re-implementation as a validation method is not new. Only its application to this product's preservation measures,
under a prospective agreement rule, is.

## 6. What the protocol must not claim

- "First" anything. Use "not found among N works examined, search date 2026-12-09".
- That scoped or protected LLM music editing is new (SeraEdit, IteraSong, arXiv:2609.34994).
- That locks beat whole regeneration in general. RevGuard and SeraEdit show a protection/completion trade-off;
  arXiv:2609.05779 shows whole-file generation winning on task success in code.
- That role decomposition helps at matched budget. Most matched-budget studies find no gain (section 3.3).
- That a preservation metric is validated by listening. MuseCPEval and SMEBENCH did their own validation; ours has no
  listener evidence (candidate-studies.md 2.3 item 8).

## 7. Open items and handover

1. Register: 22 works here are new (marked **new**). If P06 cites any, add them to the register first with a full
   read. Priority for a full read: SMEBENCH, MuseCPEval, Not that Groove, Composer's Assistant 2, MIDI-GPT, At Equal
   Inference Cost (check its record date), MMM-C (already named in master 7.3).
2. SeraEdit is the decisive prior work for D1. Before P06, re-read its R1 sections 3.1-3.2 for the task source,
   budget and refusal rule, and decide whether D1 should report "wrong refusal" as a secondary (SeraEdit's main
   cost).
3. If O02 picks the `aisong` route for W, add the matched-budget role literature (3.3) to the protocol's related
   work and hypotheses.
4. If D2 is picked, check MuseCPEval's facet metrics before writing option (2).

### Queries (topic words only; 2026-12-09)

OpenAlex `search` (filter from 2019-01-01): large language model symbolic music editing; LLM MIDI editing
instruction; text-guided music editing symbolic constraints; music infilling preserve context user-specified region;
co-creative music tool lock user control generative; human-AI co-creation partial regeneration region selection;
multi-agent versus single agent equal compute budget; LLM output verification external validator repair loop;
minimal edit preservation metric LLM editing unchanged content; instructed code editing overediting unchanged lines;
symbolic music editing benchmark instruction; LLM agent music composition tool use DAW editing; preservation of
unedited content LLM document editing; LLM delegation document corruption edits; scoped regeneration whole
regeneration comparison generative; independent oracle validation of evaluation metrics generative music; automatic
music evaluation metric validity agreement independent implementation; differential testing music software MIDI
parser; role-based multi-agent LLM music generation evaluation; LLM-modulo verifier critics constraint satisfaction
plan; edit distance symbolic music similarity preservation; multitrack music machine interactive bar infilling user
study; LLM music agent multitrack MIDI tools natural language revision; N-version independent implementation
cross-check measurement software scientific; metamorphic testing music generation evaluation; LLM agent constraint
preservation protected content regression edit; mir_eval transparent implementation common music information
retrieval metrics; implementation differences evaluation metrics reproducibility music information retrieval;
objective evaluation symbolic music generation metrics toolkit; test oracle independent implementation differential
testing evaluation scripts discrepancies.

arXiv API (abstract fields): symbolic music + editing + language model; MIDI + edit + LLM; music + infilling +
constraint; multi-agent + single agent + budget; multi-agent + single-agent + same budget; over-editing; edit
locality + LLM; music + agent + verifier; co-creative + music + control; music editing + symbolic; MIDI + language
model + agent; music + multi-agent + LLM; single agent + multi-agent + matched; equal budget + agents + LLM; edit +
preserve + unchanged + LLM; locked + generation + music; constraint + symbolic music + LLM; metric + symbolic music +
validity; inpainting + MIDI + control; music + LLM + revision + multitrack; iterative + music + edit + LLM; role +
agents + music + composition; multi-agent + decomposition + editing; independent + reimplementation + metrics +
music; title music + edit; evaluation + implementation + discrepancy + metric; same metric + different
implementations.

Crossref `query.bibliographic` (from 2019): large language model symbolic music editing constraints; music
co-creation locking regenerate selected region; multi-agent LLM versus single agent matched token budget; symbolic
music editing large language model agent; interactive music infilling user control evaluation study; large language
model MIDI revision tool calls user preserved material.
