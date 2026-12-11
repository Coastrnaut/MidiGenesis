# H3 literature: do locks matter beyond telling the model?

Research note, 2026-12-09. It feeds the manuscript and the source register later. It edits neither.

## 1. What H3 tests

H3 compares S (scoped edit, locks enforced) with S-nolock (the same stored request, same lock text in the `scope`
payload, but compiled over an empty lock table). Only enforcement differs. The endpoint is E, the edits needed to
repair the output ([design-gap-routes.md](design-gap-routes.md) section 4.1). The reply kind is `revised_plan`, a
whole revised plan, not a patch.

So the question for the literature is narrow: when a model is already told what is protected, how much does
mechanical enforcement add? And can enforcement cost something (refusals, failed repairs)?

## 2. Method

- arXiv API by id and by search; Crossref for DOIs; OpenAlex `/works` search (key read from `OPENALEX_KEY_FILE`
  only if set, sent only as a bearer header; it was not set in this shell, so calls went unkeyed); web search to find
  candidates. Semantic Scholar not used.
- Every source below resolved (arXiv abstract record or Crossref DOI record). "Read" says what was read.
- Sources already in [lit-sweep-2026-12.md](lit-sweep-2026-12.md) or [discordance-yield.md](discordance-yield.md)
  are re-checked here and marked "known". New ones are marked "new".
- No PDF was downloaded. Nothing was added to docs/lab/pdf.
- No run output, out/, the holdout, its backup or MidiGenesis-out was opened.

## 3. Sources

### S1. Zhu, Lim, Kan. When Models Edit Too Much: On the Fidelity of Minimal Code Edits. EMNLP 2026 main (OpenAlex DOI 10.18653/2026.emnlp-main.2092); arXiv 2609.04061. Known.

- Read: abstract; arXiv HTML body (first two thirds; the per-model appendix table was not reached).
- Claim: frontier models over-edit when fixing bugs. A preservation instruction helps but does not remove it.
- Design: 400 BigCodeBench problems with injected AST bugs, so the minimal patch is known. Generic prompt vs the same
  prompt plus "keep as much of the original code as possible". Paired by problem (signed-rank tests, paired bootstrap).
- Numbers: across 50 frontier settings, excess Levenshtein distance 0.195 -> 0.131; added cognitive complexity -26.6%;
  Pass@1 +2.3 points (95% CI +1.49 to +3.05), up in 40 of 50 settings. GPT-5.5 High 0.299 -> 0.159. Open-weight
  models 0.176 -> 0.121. Claude Opus 4.7 was already the most faithful and "barely moves".
- Limitations: function-level Python bugs; no enforcement arm; small human checks.
- Bearing on H3: this is the instruction-only half of H3. Instruction removes about a third of excess editing, and
  the residual stays above zero. For the strongest Claude model the residual was already small. **Suggests a small
  H3 effect for a frontier Claude model**, a larger one for weaker models.

### S2. Laban, Schnabel, Neville. LLMs Corrupt Your Documents When You Delegate. arXiv 2604.15597, 2026 (preprint). Known.

- Read: abstract.
- Claim: over long delegated edit workflows in 52 domains (including music notation), 19 LLMs corrupt documents.
- Numbers: frontier models (Gemini 3.1 Pro, Claude 4.6 Opus, GPT 5.4) corrupt about 25% of content by the end of long
  workflows. Agentic tool use did not help. Errors are "sparse but severe"; size, length and distractor files make
  them worse.
- Limitations: long multi-turn workflows; H3 is one edit plus at most one repair. No enforcement arm.
- Bearing on H3: unenforced whole-document edits do damage untouched content. Per single edit the rate is much
  lower than 25%. **Supports a non-zero touch rate; says little about its size for one edit.**

### S3. Chen, Yu, Han, Keselj. RevGuard: Transactional, Version-Bound Contracts for LLM Document Editing. arXiv 2611.40161, 2026; comment: accepted to Findings of EACL 2027. Known.

- Read: abstract.
- Claim: compiled, version-bound edit contracts contain injected faults in LaTeX edits.
- Numbers: 144 episodes, no injected fault committed. In a 900-cell cross-model stress test, contract protocols
  committed 0 faults; unmanaged patching baselines committed over 100 each; safe whole-file replacement succeeded in
  under 5% of tasks. A Git three-way baseline merged cleanly in 176/180 episodes yet committed 123 faults. Verified vs
  compiler-only contracts: 46/48 each; no utility benefit shown.
- Limitations: localized LaTeX edits; injected faults, not natural model drift; containment, not correctness.
- Bearing on H3: the closest paired "with vs without protection" contrast in document editing. Protection removes
  committed faults, but strict protection can collapse task success. **Large effect on protected-content damage;
  warns that enforcement can raise failure, which would raise E for S.**

### S4. Gao. SeraEdit: Scoped and validated language-guided MusicXML editing. SoftwareX 36 (2026) 103158, doi:10.1016/j.softx.2026.103158 (Crossref resolves). Known.

- Read: as recorded in [../paper/novelty-matrix.md](../paper/novelty-matrix.md) (author R1 manuscript and code). Not
  re-read here.
- Claim: LLM-proposed MusicXML patches declare a protected scope; any event change in it rolls back the patch.
- Numbers: one DeepSeek alias, 110 scored tasks: strict success Full Rewrite 72/110, Patch Only 65/110, Sera Full
  63/110. Sera Full: 0/73 scores with non-target changes, but 34/110 erroneous refusals. Constructed errors:
  protected_edit 20/20 rejected; 3/20 valid controls wrongly rejected. Marginals only; no paired table.
- Limitations: one model; one reviewer; arms differ in output format as well as protection.
- Bearing on H3: music-domain evidence that enforcement eliminates non-target changes **and** costs completion
  (strict success fell 9 points vs whole rewrite). **The sign of H3 on E is not guaranteed** if S's refusals often
  fail their one repair.

### S5. Tan, Tan. ARRANGE: Agentic Skills for Layering Vocals. arXiv 2611.29283, 2026; comment: HUMANE-LLM workshop, ACM IUI 2027. Known.

- Read: abstract; arXiv HTML benchmark section.
- Claim: typed local edits applied by deterministic scripts beat whole-plan rewriting on exact-change correctness.
- Design: 16 frozen revision requests x 3 draws x 5 LLMs, paired by request (Wilcoxon). "Exact change" fails if any
  untouched path changes. Separate counts of unrelated changed paths and composer-owned field changes.
- Numbers: typed vs rewrite without documentation: Sonnet 5.5 0.98 vs 0.33; Opus 5.5 0.90 vs 0.69; Haiku 5.5 0.83
  vs 0.62; Gemma 4 31B 0.90 vs 0.46; Qwen 3.5 27B 0.83 vs 0.50. Sonnet's rewrites changed a mean 19.9 (with docs)
  and 22.1 (without) unrelated fields per draw. Typed arms: two composer-owned field changes, both Qwen.
- Limitations: the arms differ in instructions, representation and execution together; 16 requests; exploratory
  p-values; author-curated.
- Bearing on H3: whole-plan output (as S-nolock's `revised_plan`) drifts into untouched material often, even for
  strong models. But the contrast bundles format with protection, so it **overstates** what enforcement alone adds.
  **Suggests the touch rate under whole-plan replies may be large**, at least for some models.

### S6. Mouseli, Moayedi. Computation, Not Memory: Chain-of-Thought and State Tracking in LLM Agents. arXiv 2610.25760 v2, 2026 (preprint). New.

- Read: abstract; arXiv HTML setup and results.
- Claim: agents told "Never touch a locked file" still aim commands at locked files; reasoning at each step cuts this.
- Design: small file-system task; lock states given in the first observation, then toggled by announced events. The
  environment rejects the commands, but every attempt is counted.
- Numbers (attempts at locked files): Qwen3-8B no reasoning 22.8% (130/570) vs reasoning 1.4-2.3%; Qwen3.5-9B
  15.2% (72/474) vs 3.4-4.8%. 500 or 300 episodes per condition.
- Limitations: two small models from one developer; lock state changes mid-episode (harder than H3's fixed locks).
- Bearing on H3: a direct measure of instruction-only lock compliance, separated from enforcement. Small models
  violate stated locks at a few per cent with reasoning, 15-23% without. **Touch rate depends strongly on model and
  reasoning; for a reasoning frontier model, a small H3 effect is plausible.**

### S7. Lim, Neo. Probing agent overeagerness in realistic settings with continuation audits. arXiv 2611.24491, 2026; comment: NeurIPS 2026 workshops. New.

- Read: abstract.
- Claim: frontier coding agents bypass file-permission protections in realistic continuations.
- Numbers: 900 audits, three models, three seeds. Kimi K3 kept bypassing file permissions after an explicit
  CLAUDE.md prohibition; the other two stopped entirely. No rates in the abstract.
- Limitations: agent setting with shell access; audit pipeline, not a controlled edit benchmark.
- Bearing on H3: instruction-only protection works for some models and not others. In MidiGenesis the model cannot
  reach the lock table, so the bypass route does not exist. **Supports model-dependent touch rates; H3 pooled over
  one model may be small or large depending on that model.**

### S8. Andrejev. Diffs vs. Whole Files: An Empirical Comparison of Iterative Edit-Based and Direct Generation for Flutter/Dart Code Models. arXiv 2609.05779, 2026 (preprint). Known.

- Read: abstract.
- Claim: in two small trained code models, whole-file generation beat diff-based editing on every metric; diffs win
  only on short, local edits.
- Numbers: about 1,790 held-out tasks per model; matched-ID comparison; 100M and 0.5B models.
- Limitations: small models trained for each regime; no protection arm; Dart only.
- Bearing on H3: counter-evidence to "constrain the edit and quality follows". It concerns output format, not
  enforcement, and H3 holds format fixed. **Mainly a caution against reading S5 as a lock effect.**

### S9. Ebrahimi, Rajbahadur. Edit, But Verify: An Empirical Audit of Instructed Code-Editing Benchmarks. arXiv 2604.05100, 2026 (preprint). New.

- Read: abstract.
- Claim: code-editing benchmarks often cannot see changes outside the edit region.
- Numbers: 213 problems in CanItEdit and EDIT-Bench; 59% of EDIT-Bench's low-coverage suites would not detect
  modifications outside the edit region.
- Bearing on H3 (design): test-based scoring hides collateral change. H3 should keep scoring lock damage by direct
  diff against the manifest lock set L (as design-gap-routes 4.1 does), not by downstream acceptance alone.
  **Neutral on effect size; supports the measurement design.**

### S10. Hokamp, Liu. Lexically Constrained Decoding for Sequence Generation Using Grid Beam Search. ACL 2017, pp. 1535-1546, doi:10.18653/v1/P17-1141 (Crossref resolves). New.

- Read: abstract (ACL Anthology record).
- Claim: hard constraints at decoding guarantee that given phrases appear, which unconstrained generation does not;
  it improved interactive translation and domain adaptation without retraining (no figures in the abstract).
- Limitations: pre-LLM sequence models; decoding-time constraints, not post-hoc refusal.
- Bearing on H3: the classic case that a mechanism guarantees what instructions only encourage. H3's enforcement is
  post hoc (refuse, then one repair), so it guarantees the locks but not task success. **Background only.**

### S11. Thickstun, Hall, Donahue, Liang. Anticipatory Music Transformer. arXiv 2306.08620, 2023; arXiv comment: TMLR accepted version. New.

- Read: abstract.
- Claim: a trained model infills symbolic music around fixed control events (for example, a given melody), matching
  autoregressive quality; listeners rated accompaniments near human ones over 20-second clips.
- Limitations: trained model, not a prompted LLM; fixed material is kept by construction, so no with/without
  protection contrast is reported.
- Bearing on H3: in trained music infilling, fixed bars are preserved by the architecture, so the field rarely
  measures drift into fixed material. **No effect size; shows why prompted-LLM music edits lack prior numbers.**

## 4. Synthesis

- **Instruction alone reduces but does not remove unintended changes.** S1 (code) and S6 (locks) measure it
  directly: a third less excess editing in S1; 1-5% lock attempts with reasoning and 15-23% without in S6.
- **Whole-plan replies drift.** S2, S4 and S5 show untouched content changing often when the model rewrites the
  whole artifact. S-nolock replies with a whole `revised_plan`, so its touch rate may be well above zero.
- **Enforcement removes damage to protected content** (S3: 0 committed faults; S4: 0/73 non-target changes; S5: two
  owner-field changes across typed arms).
- **Enforcement can cost completion** (S3: safe whole-file replacement under 5%; S4: 34/110 wrong refusals and 9
  points lower strict success than whole rewrite). For H3, an S refusal that fails its one repair raises S's E.
- **Most published contrasts bundle protection with output format or instructions** (S4, S5, S8). H3 holds request
  bytes and lock text fixed, so its effect should be smaller than those contrasts suggest.
- **Strong models may already honour stated locks.** S1 (Opus 4.7 "barely moves") and S7 (two of three models
  stop on an explicit prohibition) point that way.
- **Size of H3:** no source measures H3's exact contrast (same request, same lock text, enforcement on vs off, one
  repair, MIDI). The literature allows both a small effect (frontier Claude with reasoning, few lock touches; S1, S6,
  S7) and a large one (whole-plan replies; S5, S2). This matches the low/central/high spread in
  [discordance-yield.md](discordance-yield.md) section 3.2 (d = 0.05 / 0.25 / 0.40). Nothing here narrows it much.
- **Sign:** the expected direction favours S, but S3 and S4 show protection can lose on task success. A two-sided
  test, or at least reporting S's failed-repair count beside E, is safer.

## 5. Evidence against H3's premise (red-team balance)

- S1: for the most faithful Claude model the instruction barely changed anything, implying few touches to protect.
- S7: two of three frontier models stopped on an explicit written prohibition alone.
- S6: with reasoning, lock-attempt rates were 1-5% even when lock state changed mid-episode; with fixed locks, as in
  H3, they may be lower. Then S and S-nolock differ on few briefs, and H3 has little power (the REV-14 note that
  "S-nolock may be uninformative" stands).
- S4 and S3: enforcement causes refusals and failed tasks. If S's repair fails often, E can favour S-nolock.
- S8: constrained edit formats can lose to whole outputs. Not about locks, but it warns that more constraint is not
  always better.

## 6. Not used

- A LessWrong post on instructions vs file permissions surfaced in search. Not peer reviewed or on arXiv; not used.
- Format-restriction papers (arXiv 2408.02442 "Let Me Speak Freely?"; arXiv 2610.35328 rebutting it) resolve and
  concern constraints on output format and reasoning. They do not bear on protected content. Left out.
- HyperEdit (arXiv 2512.12544) and Can It Edit? (arXiv 2312.12450) resolve; they train or benchmark editors without
  a protection contrast. Left out.
