# Lit sweep 2026-12: integration into the claim records

Date: 2026-12-09. Source list: [lit-sweep-2026-12.md](lit-sweep-2026-12.md). Scope: the ten works the research lead
named for C01, C04, C05, C06/C13, C07 and C20. manuscript.md and the argument nodes were not changed.

## Method

- Each work was checked against its own record before it was added: the arXiv API (versions, authors, comments),
  the arXiv HTML full text where one exists, Crossref `/works/<doi>` and OpenAlex `/works` (no key). No PDF was
  downloaded or cached. No personal data was sent.
- HTML full texts were read through a text extraction tool. Section, table and figure locators are the ones found
  in that text. Where only an abstract was available, the locator says "Abstract" and `access` is `abstract_only`.
- Qualifiers and the partial contradiction are entries in `reasons[].contrary` with `stance: mixed`. They are never
  counted. The two C07 supports are entries in `reasons[].links`. They have no independent review and no cached PDF
  hash, so they do not count under the integrate.py `countable` rule (verdict `unreviewed` in SOURCES.md).
- Directness follows the REV-02 rule: direct only if the study tests the reason's mechanism on symbolic or
  LLM-driven music, or tests the exact property the reason names. Otherwise indirect. Borderline cases were rated
  indirect.
- Each addition has a `wording_log` entry tagged "lit sweep 2026-12". Red-team answers are `review_response` items
  (round "lit sweep 2026-12", ids LS-nn) with answer types a/b/c/d. Screening rows and one search-log line per
  claim were also added.

## Additions

| Claim / reason | Work | Kind | Directness | Access | Counted |
|---|---|---|---|---|---|
| C05-R1 | Laban, Schnabel, Neville. LLMs Corrupt Your Documents When You Delegate. arXiv 2604.15597 (preprint) | contrary, stance mixed (contradicts in part) | indirect | full text (HTML v1) | no (contrary entry) |
| C05-R1 | Rajesh et al. Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. arXiv 2610.29060 (preprint) | contrary, mixed (qualifier) | direct | full text (HTML v1) | no |
| C07-R4 | Tan, Tan. ARRANGE: Agentic Skills for Layering Vocals. arXiv 2611.29283 (preprint; HUMANE-LLM workshop per arXiv comment) | link (supports) | direct | full text (HTML v2) | no: unreviewed, no cached PDF hash |
| C07-R4 | Laban et al. (same work as above) | link (supports by analogy) | indirect | full text (HTML v1) | no: unreviewed, no cached PDF hash |
| C04-R1 | Tarshish et al. SAFEdit. arXiv 2604.25737 (preprint; EQUISA at EASE 2026 per arXiv comment) | contrary, mixed (qualifier) | indirect | full text (HTML v1) | no |
| C01-R1 | Wu. PerMuCo pilot. DOI 10.1145/3839592.3839710 (conference paper) | contrary, mixed (qualifier) | direct | abstract only | no |
| C01-R1 | Chen et al. Agogic. arXiv 2608.03999 (preprint) | contrary, mixed (qualifier) | indirect | full text (HTML v1, read in part) | no |
| C06-R4 | Yu, Guo. ACCR. IEEE Access 14:176775-176789, DOI 10.1109/access.2026.3751322 | contrary, mixed (qualifier) | indirect | abstract only | no |
| C13-R3 | ACCR (same work) | contrary, mixed (qualifier) | direct | abstract only | no |
| C20-R1 | Rover et al. Same Prompt, Different Answer. DOI 10.21203/rs.3.rs-9096283/v1 (Research Square preprint, not peer reviewed) | contrary, mixed (qualifier) | direct | abstract only | no |
| C20-R1 | Khatchadourian, Franco. LLM Output Drift. arXiv 2511.07585 (preprint; AI4F at ICAIF 2025 per arXiv comment) | contrary, mixed (qualifier) | indirect | abstract only | no |
| C20-R1 | Gond et al. LLM-42. SOSP 2026, pp. 916-931, DOI 10.1145/3830418.3843901 (arXiv 2601.17768v2 read) | contrary, mixed (qualifier) | indirect | full text (arXiv v2 HTML) | no |

## Verification notes per work

- **Laban et al. (2604.15597).** arXiv v1, 2026-04-17, no venue. 310 environments, 52 domains (music notation
  among them), 19 LLMs. Frontier models end 20 interactions at 80.9, 73.1 and 71.5 reconstruction (Table 1), about
  25% corrupted. Sec 4.2 and Table 3: all four GPT models tested with tools did worse with tools, about 6 points more
  loss (GPT 5.4: 68.3% vs 71.5%). Appendix M.1: the tools were read_file, write_file (overwrites whole files),
  delete_file, run_python and finish. No content checker. The authors say the harness is not an optimized agent.
  There is no per-domain music result.
- **Derivation Depth (2610.29060).** arXiv v1, 2026-10-21, no venue. Table 2: 100% when the report states the
  verdict, 0% when the verdict is flipped. Table 4: 100% adoption of wrong verdicts on synthetic items and 33-100% on
  GuitarSet keys. Table 3: modulation 57-81% one step away (open models), 0-26% at d2, 0-1% at d3. Gemini 3.6 Flash
  holds 86% and 82%. The models get text reports and audio, not scores.
- **SAFEdit (2604.25737).** 445 EditBench tasks, GPT-4.1 for every agent. 68.6% vs 60.0% for ReAct (Table 1).
  Correction to the sweep: iteration caps *were* matched (at most three refinements each). Tokens and calls were not
  reported, and SAFEdit uses more calls (Sec 6.5). The 17.4 points are SAFEdit's final result against its own first
  try (51.2%, Table 3). That is not an ablation, and the ReAct baseline also refined.
- **PerMuCo.** Crossref identity (Kang Wu, pp. 741-747, 2026-05-22). Abstract from OpenAlex: first-attempt
  zero-violation rate 35% to 45%, and 85% (17/20) after the music21 refine loop, with violations 2.25 to 0.45. It is a
  single-author pilot. Full text not read.
- **Agogic (2608.03999).** Fine-tuned in one SFT stage. Table 1: PMT FMD 159 vs 285-286 at 0.8B, and 156 vs 272-285
  at 27B. The decode-time constraint raised instrument F1 from 0.28 to 0.60. There is no plan arm. Earlier screened
  out for C01-R3 (RP-040). It is now included for C01-R1 as a qualifier.
- **ACCR.** Crossref identity. The IEEE Xplore page gave no readable text, so this rests on the OpenAlex abstract only.
  Internal adherence 0.650809 to 0.697812 (difference 0.047003, CI 0.039962-0.054056). Key agreement 251/596 vs
  244/596. CLaMP 3, CLAP and reward intervals span zero, with lower CLAP and reward point estimates.
- **ARRANGE (2611.29283).** v2, 2026-12-08. Sec 5.1 and Table 2: 16 requests (7 real, 9 synthetic) x 3 draws x
  4 conditions x 5 models. Typed operations score 0.83-0.98. Rewrites score 0.33-0.69 without documentation and
  0.38-0.73 with it. Sonnet's rewrites changed 19.9 and 22.1 unrelated fields per draw. Typed operations still
  changed protected fields twice (Qwen). The edits are to an arrangement plan, not to score bars. One composer, who
  is also the author.
- **LLM-42.** Crossref (SOSP 2026) and arXiv 2601.17768v2 (same title and authors). The full text read is the arXiv
  version. SGLang on four H100s: within 3% of the non-deterministic best case. One hardware and software setup.
  Nothing on hosted APIs.
- **Rover et al.** Crossref abstract: 4,104 runs, 8 models, 5 providers. 22.1% exact repeats for API-served models
  vs 95.6% for local ones. The Research Square page returned only its title.
- **Khatchadourian and Franco.** arXiv abstract: at T=0, Granite-3-8B and Qwen2.5-7B were 100% consistent and
  GPT-OSS-120B 12.5%, with 16 runs per condition. Granite ran hosted (watsonx.ai) and Qwen locally (Ollama).

## Wording narrowed

**C05 (revised_claim).** After the StruSpec sentence, inserted:
"Tool access by itself is not enough: in one preprint on long delegated document edits (52 domains, music notation
among them), four models given generic file and Python tools damaged documents more than without tools, and in one
music-analysis preprint models followed a tool's stated conclusion even when it was wrong and failed more often as
the reasoning left to them grew."

**C20 (revised_claim).** "... off by default) but not reproducible;" became:
"... off by default) but not shown to be reproducible: on the hosted API path identical temperature-0 requests often
return different outputs (22.1% exact repeats against 95.6% for local models in one preprint), and whether the local
Qwen path repeats under fixed hardware, software and settings is untested here (self-hosted serving can be made
deterministic, as in LLM-42, but LM Studio is not such a design);"

No other claim wording changed. C01, C04, C06, C13 and C07 already state the points these works make.

**Follow-up for the lead (not done here).** The C05 and C20 argument nodes (argument-nodes/C05.md and C20.md,
"Claim (final)") and the manuscript still carry the earlier wording. They need the same narrowing.

## Red-team answers

- **C05 LS-01, Laban et al. (answer b, narrower wording).** Partly conceded. The study gave no fact-returning check
  of the rule an edit must keep. Its tools overwrite whole files and run Python, and nothing checked the content. So
  it does not refute R3 (validators reject the violations they check). It does refute the broad reading that tool
  access lowers damaging edits: a code tool that could have run checks was there and did not help. The claim now
  says that tool access by itself is not enough. Limits: preprint, four GPT models with tools, an unoptimised
  harness, no music result by itself.
- **C05 LS-02, Derivation Depth (answer c).** Conceded. R1 already says that models adopt whatever a tool returns.
  This adds direct music evidence and a new condition: the benefit holds only as far as the tool output needs no
  further derivation. It is named in the narrowed claim. CS-6 should fix the derivation depth per arm and include
  wrong-fact cells.
- **C04 LS-01, SAFEdit (answer c).** Conceded as a conditional gain, which is what the claim says. Iteration caps
  were matched, but tokens and calls were not. The 17.4 points are not an ablation, and the baseline also refined, so
  the gain cannot be split between decomposition and the test-driven verifier. No wording change.
- **C01 LS-01, PerMuCo (answer c).** Already conceded ("checking ... can raise adherence without a plan"). CS-3 must
  give the direct-notes arm the same check-and-repair allowance.
- **C01 LS-02, Agogic (answer c).** A confound, not a contradiction: the models are fine-tuned and there is no plan
  arm. CS-3 must fix the representation and decoding constraints of the direct arm in advance.
- **C06 LS-01, ACCR (answer c).** Consistent with the claim that nothing is shown about musical quality. ACCR is
  selection, not revision. Best-of-N against the same check is the baseline (CS-5).
- **C13 LS-01, ACCR (answer c).** Mostly supports R3's caution: the internal measure rose and the independent ones
  did not move significantly. Conceded that it shows no significant loss, so it is not evidence that proxies lower
  what they do not measure.
- **C20 LS-01, Rover et al. (answer b).** Accepted. The wording is narrowed to the API path, and the local path is
  marked untested.
- **C20 LS-02, Khatchadourian and Franco (answer b).** Accepted. It narrows the wording further: a hosted small model
  was also exactly repeatable, so the API path "often" fails to repeat, not always.
- **C20 LS-03, LLM-42 (answer c).** Conceded. Self-hosted determinism is attainable, but LM Studio does not use such a
  design and local repeatability was not measured.
- **C07, ARRANGE and Laban (supports).** Nothing found contradicts C07. ARRANGE is the closest support, but its
  benchmark is small (16 requests), project-curated and on a workshop track, with one composer who is also the
  author. Both links are uncounted until an independent review reads them and a PDF is cached and hashed.

## Counts

`python -I tools/integrate.py`, then `python -I tools/build_sources.py --offline` (0 network requests).

| Measure | Before | After |
|---|---|---|
| Counted links | 392 | 392 |
| Unique works with a counted link | 317 | 317 |
| Indirect counted links | 196 | 196 |
| Links proposed | 493 | 495 |
| Links without any review | 2 | 4 |
| Contrary entries | 527 | 537 |
| Works in the source register | 697 | 707 |
| Reasons with at least 2 counted links | 80 | 80 |

No counted total moved. Every addition is either a contrary entry (never counted) or an unreviewed link.
