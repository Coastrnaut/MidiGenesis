# C05 and C20: manuscript edits for the narrowed wording

Date: 2026-12-09. Source: [lit-sweep-integration.md](lit-sweep-integration.md) (commit c7f5935b6), which narrowed
the `revised_claim` in `docs/lab/paper/evidence/literature/C05.json` and `C20.json`. The argument nodes
`argument-nodes/C05.md` and `C20.md` now carry the new wording in "Claim (final)".

`manuscript.md` was not edited here: another check is reading it. This file lists each place to change. Line numbers
are those of `manuscript.md` at a20ebd4bc and are only a guide; find each place by its anchor phrase. Old text is
exact, including line breaks. Apply the edits in one change, with the reference entries at the end.

## Summary

| # | Claim | Section | Line | Anchor phrase |
|---|---|---|---|---|
| 1 | C20 | 5.1 X1: Determinism | 462 | "so LLM outputs are recorded, not reproducible." |
| 2 | C20 | 9. Claims not made, item 10 | 992 | "10. Determinism beyond one machine and build" |
| 3 | C20 | 10. Conclusion | 1056 | "and LLM results remain recorded, not reproducible." |
| 4 | C20 | Reproducibility statement | 1083 | "the model step is not reproducible." |
| 5 | C20 | G.1 X1: Determinism | 1908-1909 | "so LLM results are recorded, not" |
| 6 | C20 | I.5 Conclusion (first revision) | 2627-2628 | "LLM results remain\nrecorded, not reproducible." |
| 7 | C05 | 5.11 Exploratory provider observations | 740-741 | "interpreters, not note inspection. None of this tests" |
| 8 | C05 | G.11 Exploratory provider observations | 2396 | "Musical diagnoses are untested, and validators err" |
| 9 | both | References | 1164-1218 | four new entries (a fifth optional) |

Eight text edits and four reference entries. Songwriter guide: no edit needed (see the last section).

## C20 edits

C20 now says LLM results are "not shown to be reproducible", not "not reproducible". The hosted API path often does
not repeat at temperature 0. The local Qwen path is untested here. Long forms go where the manuscript already
cites evidence (edits 1 and 5); short forms go in lists and conclusions.

### Edit 1. Section 5.1 X1: Determinism (line 462)

Anchor: "so LLM outputs are recorded, not reproducible."

Old:

```
temperature 0 (Atil et al. 2025; Ouyang et al. 2025), so LLM outputs are recorded, not reproducible. Repetition on one
```

New:

```
temperature 0 (Atil et al. 2025; Ouyang et al. 2025), so LLM outputs are recorded but not shown to be reproducible: on
the hosted API path identical temperature-0 requests often return different outputs (22.1% exact repeats against 95.6%
for local models in one preprint; Rover et al. 2026), and whether the local Qwen path repeats under fixed hardware,
software and settings is untested here (self-hosted serving can be made deterministic, as in LLM-42 (Gond et al.
2026), but LM Studio is not such a design). Repetition on one
```

### Edit 2. Section 9 Claims not made, item 10 (line 992)

Anchor: "10. Determinism beyond one machine and build"

Old:

```
10. Determinism beyond one machine and build, or for the LLM step. LLM outputs are recorded, not reproducible.
```

New:

```
10. Determinism beyond one machine and build, or for the LLM step. LLM outputs are recorded but not shown to be
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested.
```

### Edit 3. Section 10 Conclusion (line 1056)

Anchor: "and LLM results remain recorded, not reproducible."

Old:

```
and LLM results remain recorded, not reproducible. The registered primary question stays unanswered here and passes
```

New:

```
and LLM results remain recorded but not shown to be reproducible (hosted outputs often differ at temperature 0; local
Qwen repeatability is untested). The registered primary question stays unanswered here and passes
```

### Edit 4. Reproducibility statement and artifact availability (line 1083)

Anchor: "the model step is not reproducible."

Old:

```
the model step is not reproducible.
```

New:

```
the model step is not shown to be reproducible (hosted outputs often differ at temperature 0, and local Qwen
repeatability is untested).
```

The old text sits mid-line ("...only from a hash-verified restore; the model step is not reproducible. Outside
readers cannot yet"). Replace only the quoted sentence.

### Edit 5. Appendix G.1 X1: Determinism (lines 1908-1910)

Anchor: "so LLM results are recorded, not"

Old:

```
al. 2025, no equal test outputs for 48% to 76% of code tasks over five requests), so LLM results are recorded, not
reproducible (by default as hashes and the musical result; prompt and reply text only with opt-in transcripts,
Section 3.4). Repetition on one machine is not replication, robustness or correctness.
```

New:

```
al. 2025, no equal test outputs for 48% to 76% of code tasks over five requests), so LLM results are recorded but not
shown to be reproducible (by default as hashes and the musical result; prompt and reply text only with opt-in
transcripts, Section 3.4). In one preprint, API-served models repeated their own temperature-0 outputs in 22.1% of
4,104 runs and locally deployed models in 95.6% (Rover et al. 2026, abstract only, not peer reviewed); in another,
two 7-8B models repeated exactly, one of them hosted, so the hosted path often fails to repeat, not always
(Khatchadourian and Franco 2025). Whether the local Qwen path repeats under fixed hardware, software and settings is
untested here: self-hosted serving can be made deterministic (LLM-42, Gond et al. 2026), but LM Studio is not such a
design. Repetition on one machine is not replication, robustness or correctness.
```

### Edit 6. Appendix I.5 Conclusion (first revision) (lines 2627-2628)

Anchor: "LLM results remain" at the end of line 2627.

Old:

```
results were produced, which does not mean that they do (Pineau et al. 2021; Raji et al. 2020). LLM results remain
recorded, not reproducible.
```

New:

```
results were produced, which does not mean that they do (Pineau et al. 2021; Raji et al. 2020). LLM results remain
recorded but not shown to be reproducible; local Qwen repeatability is untested.
```

### C20 places checked and left unchanged

- Abstract (lines 37-38) and Thesis (line 84): "repeatable on one machine and build" and "reproducible in the narrow
  sense of repeatable" are about the deterministic realisation of recorded plans, not the LLM step. They match C20.
- Line 291 and line 1644: "model versions are recorded, not pinned" is about version names, not output repeats.
- Line 858: defines "Reproducible" as same-machine, same-build repeatability. Matches C20.
- Line 993: "Independent reproduction. Same-team reruns are repetitions, not reproduction." Matches C20.
- J.3 (lines 2689-2690): lists Atil and Ouyang as C20-R1 contrary entries. Optional: add the three new contrary
  entries (Rover et al., Khatchadourian and Franco, LLM-42), which are recorded in `evidence/literature/C20.json`.

## C05 edits

C05 now adds: "Tool access by itself is not enough". The two sources are preprints and not counted links (contrary
entries in `evidence/literature/C05.json`), so the manuscript names them as preprints.

### Edit 7. Section 5.11 Exploratory provider observations (lines 740-741)

Anchor: "interpreters, not note inspection. None of this tests"

Old:

```
Gou et al. 2024), but this was shown for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters, not note inspection. None of this tests
whether tools help.
```

New:

```
Gou et al. 2024), but this was shown for search, a calculator (one fine-tuned model) and, by small or mixed margins, interpreters, not note inspection. Tool access
by itself is not enough: in one preprint on long delegated document edits (52 domains, music notation among them),
four models given generic file and Python tools damaged documents more than without tools (Laban et al. 2026), and
in one music-analysis preprint models followed a tool's stated conclusion even when it was wrong and failed more often
as the reasoning left to them grew (Rajesh et al. 2026). None of this tests
whether tools help.
```

### Edit 8. Appendix G.11 Exploratory provider observations (line 2396)

Anchor: "Musical diagnoses are untested, and validators err in both directions."

Old:

```
al. 2023). Musical diagnoses are untested, and validators err in both directions. Recorded action-observation traces
```

New:

```
al. 2023). Tool access by itself is not enough: in one preprint on long delegated document edits (52 domains, music
notation among them), four GPT models given generic file and Python tools damaged documents more than without tools,
and no tool checked the content (Laban et al. 2026); in one music-analysis preprint, five models followed a tool's
stated conclusion even when it was wrong and failed more often as the reasoning left to them grew (Rajesh et al.
2026). Musical diagnoses are untested, and validators err in both directions. Recorded action-observation traces
```

### C05 places checked and left unchanged

- Section 9, item 5 (line 987): "That roles, tools, critics or several agents help." Matches the narrowed claim.
- Section 9 bullet (line 1015) and I.3 (lines 2561-2562): "Not that tools improve outcomes." Matches. Optional: add
  "and tool access by itself was not enough in two preprints (Laban et al. 2026; Rajesh et al. 2026)" to I.3.
- I.5 and Section 10 (lines 1053, 2620-2621): "whether roles or tools help" is listed as untested. Matches.
- Sections 3.5 and E.5: describe the role tools; no claim wording.

## Edit 9. References (four new entries)

The new citations need entries. Insert each in alphabetical order by first author surname. Details are from
`evidence/literature/C05.json` and `C20.json`.

After "Tristan Glatard et al. (2015)..." and before "Zhibin Gou...":

```
- Raja Gond, Aditya K Kamath, Ramachandran Ramjee and Ashish Panwar (2026). LLM-42: Enabling Determinism in LLM Inference with Verified Speculation. SOSP 2026, pp. 916-931. doi:10.1145/3830418.3843901; arXiv:2601.17768 (v2 read).
```

After "H. T. Kung and John T. Robinson (1981)..." and before "Alexander Lerch...":

```
- Philippe Laban, Tobias Schnabel and Jennifer Neville (2026). LLMs Corrupt Your Documents When You Delegate. arXiv preprint. arXiv:2604.15597. **Preprint.**
```

Before "Inioluwa Deborah Raji..." (Rajesh sorts before Raji):

```
- Rupali Rajesh, Sethuraman T, Savya Khosla, Srinidhi Sunkara, Aditya Shanmugham, Rohan Maheshwari, et al. (2026). Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. arXiv preprint. arXiv:2610.29060. **Preprint.**
```

After "Inioluwa Deborah Raji..." and before "Dimitri von Rütte...":

```
- Lucas Rover, Hugo Siqueira, Anibal Azevedo, Eduardo Bacalhau and Yara Tadano (2026). Same Prompt, Different Answer: Exposing the Reproducibility Illusion in Large Language Model APIs. Research Square preprint, not peer reviewed (abstract read). doi:10.21203/rs.3.rs-9096283/v1. **Preprint.**
```

If edit 5 keeps the Khatchadourian and Franco sentence, add a fifth entry after "Karystinaios (2025)..." and before
"Robert M. Keller...":

```
- Raffi Khatchadourian and Rolando Franco (2025). LLM Output Drift: Cross-Provider Validation & Mitigation for Financial Workflows. arXiv preprint (AI4F at ACM ICAIF 2025 per the arXiv comment; abstract read). arXiv:2511.07585. **Preprint.**
```

## Songwriter guide (docs/lab/songwriter-guide.md)

Checked for C05 and C20 statements. Not edited.

- C20: no statement. The guide says to compile with a seed but makes no repeatability or reproducibility claim.
- C05, lines 36-38 ("Tool budget"): "A limit stop is a failed attempt, not evidence that tools help or hurt;
  plan-only versus tool use is not yet measured." This already matches the narrowed claim. No change needed.
- C05, line 30: "Role tools are read, analyse and propose only; changes are staged proposals the person approves."
  A product description, not a claim that tools help. No change needed.

Optional addition after line 38, if the guide should state the new point (not required):

```
  Tool access by itself is not enough: in two preprints, models given tools still damaged documents or followed a
  wrong tool conclusion. Check tool output against the guards above.
```
