# b128: full-text checks of the four partly checked sources (follow-up to b124 E and b127)

Scope: the markers "(abstract)", "full text not checked" and "not checked against full text" in
`docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md`. Neither file was edited; replacement wording below
is for the next writer pass. Full texts came from arXiv and the Zenodo deposit only (no other service).

## Cached full texts (docs/lab/pdf, flat, gitignored)

| Source | File | sha256 |
| --- | --- | --- |
| Laban, Schnabel, Neville 2026, arXiv:2604.15597v1 (23 pp.) | c05-laban2026-delegate52-arxiv-2604.15597.pdf | e19de696479dd9f671110640bde0abd8f3741b8ec2202ab1a5ed5d731de3151f |
| | c05-laban2026-delegate52-arxiv-2604.15597.txt | 6437dc79db8deb6d02d36d236b22d0457e8b33ef4fc644711d212dc17ceca21b |
| Liu and Tang 2026, arXiv:2609.23665v3 (13 Oct 2026) | c01-liutang2026-musicconstraintbench-arxiv-2609.23665.pdf | 85a7f5a5fd581037587c035f57b61ce1a77aad8b97bb2cb1cb53d555725c170d |
| | c01-liutang2026-musicconstraintbench-arxiv-2609.23665.txt | d6913b4a02cdc2d6d5c5e0cf0f2af6804dbb2c412bd4d62db164d82b45f4a6d9 |
| Rajesh et al. 2026, arXiv:2610.29060v1 (5 pp.) | c05-rajesh2026-derivationdepth-arxiv-2610.29060.pdf | 71328c76663a12e0b39845615f87a11d31794ae2227ccb37e2d9700cb366b0ce |
| | c05-rajesh2026-derivationdepth-arxiv-2610.29060.txt | 7f50c409c0eaaad27e401c33e3dee04c6b894600d5e2e210f04ccd5df3e39785 |
| SeraEdit R1 manuscript (Zenodo 10.5281/zenodo.23117392) | zenodo-23117392-seraedit_softwarex.md (already cached 2026-12-03) | a06d02d8bc5e025156643f476ef470579d17ba2ffcc49ca5e125dfc3496d5c91 |
| SeraEdit R1 validator detection report (same deposit) | zenodo-23117392-seraedit_validator_detection_report.md (new) | be1805b146bee52ca24d71ed1095ff3541cf42b185c621249ce894e32cbb8804 |

SeraEdit: the deposit has no PDF of the R1 manuscript (only .md and .docx in
`seraedit-softwarex-r1-20261003-manuscript-snapshot.zip`, sha256 1b5b1205...f391, matching the deposit's SHA256SUMS.txt).
The cached .md is byte-identical to `manuscript/seraedit_softwarex.md` in that zip, so it is the full R1 text; no PDF
was made. The SoftwareX version of record was not reached; that caveat stays.

Text extracts: `pdftotext -enc UTF-8` (reading order). Page numbers below are PDF pages.

## Checks

### 1. Laban et al. 2026 (manuscript 908 and 1178; technical report 1403)
Full text: Section 4.2 "Agent (With Tools) vs. LLM (Without Tools)", p. 6, Table 3 and Table 4; harness in Appendix M.
A basic ReAct-style harness with file reading, writing and code execution tools; the authors say it is not an optimized
agent system. "The four tested models perform worse when operated agentically with tools than without", on average 6%
more degradation by the end of the 20-interaction simulation; the best (GPT 5.4) narrows the gap to 3 points (71.5 vs
68.3). The four are GPT-family models (GPT 5.4, 5.2, 5.1, 4.1; Table 4). Domains: 52, music notation named (abstract, p. 1).
Verdict: **supported**, and the pre-b127 stronger wording ("four models ... damaged documents more than without tools")
was also correct. "No tool checked the content" (removed by b127) is not stated in the paper; keep it removed.

Replacement wording (removes "abstract"):
- Manuscript 907-908: "in one preprint on long delegated document edits (52 domains, music notation among them), four
  GPT-family models given a basic harness with file and Python tools degraded documents more than without tools (on
  average 6% more after 20 interactions; Laban et al. 2026, Section 4.2), and"
- Manuscript 1177-1178: "yet in one preprint four GPT-family models with generic file and Python tools degraded delegated
  document edits more than without them (Laban et al. 2026)."
- Technical report 1402-1403: "There, four GPT-family models given a basic harness with generic file and Python tools
  degraded documents more than without tools, by 6% on average after 20 interactions (Laban et al. 2026, Section 4.2)."

### 2. Liu and Tang 2026 (manuscript 1228-1230, C01 falsifier)
Full text: Table 3, p. 6 ("One greedy decode against the best of eight samples reranked by the verifier (temperature 1.0;
Appendix D.8)"): Qwen3-4B zero-shot, Mixed suite, greedy 0.160, best of 8 0.393. Output format is ABC (p. 1-2, Figure 2:
the policy samples ABC rollouts; a validation gate rejects invalid ABC). Qwen3-4B-Instruct-2507 is the untrained base,
with no plan layer. Text on p. 6-7 (Section 5.3): reranking eight samples of the trained policy gives 0.897 against 0.393
for the untrained model. Verdict: **supported** (0.160, best-of-8 verifier reranking, ABC, 0.393).
Note: the v3 abstract gives 0.160 to 0.797 after 300 GRPO updates (b124 quoted 0.807 from OpenAlex, an older version; Table
3 lists 0.807 for MusicRLVR (Direct) greedy). Neither paper file cites 0.797 or 0.807, so nothing to change.

Replacement wording for 1230: "(Liu and Tang 2026, Table 3)." in place of "(Liu and Tang 2026; the 0.160 baseline is in
the abstract; reranking, ABC and 0.393: full text not checked)."

Unmarked technical report numbers (lines 52-60; b127 said not checked against full text), now checked:
0.630 and 0.044 (abstract; Figure 1 caption gives the pooled suites of 354, 614, 512 and 700 items): supported. 0.970
parseable and 0.380 all-satisfied for Llama-3.1-70B on Mixed (Section 5.2, p. 6): supported ("about 0.38" fine). Metre at
most 0.248 and length at most 0.281 (Table 23, p. 25; both MiniMax-M3): **supported only for general LLMs**: the
music-specialised ChatMusician-7B reaches 0.378 on metre, so the TR's "zero-shot general LLMs" qualifier must stay.
Key 0.767 and 0.719 (Qwen3-32B and Llama-3.1-70B, Table 23): supported. 0.580 all-satisfied over all 2,180 items for
the trained 4B (MusicRLVR Direct, Table 2): supported. Optional: add "(Table 23)" after the metre/length/key sentences.

### 3. Rajesh et al. 2026 (manuscript 910 and 1240; technical report 1403-1404)
Full text: abstract (p. 1); Finding 1, Section 3, p. 3 and Table 2: with the conclusion deliberately flipped (F1), pair
accuracy falls to 0% for every model, frontier models included, each following the wrong statement even with audio;
Table 4, p. 4: a wrong librosa analyzer conclusion and a wrong GuitarSet key annotation are also followed (33-100%).
Derivation ladder, p. 3, Fig. 2, Table 3: on modulation the three open models fall from 100% (d0) to 57-81% (d1), 0-26%
(d2) and 0% (d3); Gemini 2.5 Flash collapses at d2 (15%) while Gemini 3.6 Flash holds 86% and 82% at d2 and d3; cadence
and structure follow the same trend at different steps. The five models are audio-language models (Qwen2.5-Omni, Music
Flamingo, Audio Flamingo 3, Gemini 2.5 Flash, Gemini 3.6 Flash), tested on short synthetic MIDI-rendered pieces and 60
GuitarSet recordings.
Verdict: **supported** ("followed a wrong stated conclusion"; "failed more as the reasoning left to them grew" holds for
the open models and Gemini 2.5 Flash; one frontier model degraded little on modulation). Precision fix: say
"audio-language models".

Replacement wording:
- Manuscript 909-910: "in one music-analysis preprint, five audio-language models followed a tool's stated conclusion even
  when it was wrong, and most failed more often as the reasoning left to them grew (Rajesh et al. 2026)."
- Manuscript 1239-1240: "in one music-analysis preprint, five audio-language models followed a tool's stated conclusion
  even when it was wrong (Rajesh et al. 2026, Section 3)."
- Technical report 1403-1404: "In one music-analysis preprint, five audio-language models followed a tool's stated
  conclusion even when it was wrong. Most failed more often as the reasoning left to them grew (Rajesh et al. 2026)."

### 4. SeraEdit R1 manuscript (manuscript Table 1, line 216; technical report 170-171)
Full text: R1 manuscript Section 3.2 "Constructed-error detection" (cached .md lines 289-318) and abstract (lines
18-23): nine labeled mutation families on each of 20 synthetic sources plus one valid control per source (180 invalid,
20 controls); an ignored `dynamic_equals` postcondition was found and fixed (0/20 to 20/20 on the same cases); "All 180
invalid patches were rejected after the fix"; 3 of 20 valid controls rejected (grace-note dynamics changed in
export/re-import). Deposit report VALIDATOR_DETECTION_REPORT.md: stale_source 20/20 and protected_edit 20/20 with the
designated codes. Section 3.1: one DeepSeek alias on 120 development tasks; Sera Full 0/73 scores with leakage, 34/110
erroneous refusals: matches technical report 172-174.
Verdict: **supported** against the R1 manuscript. The separate caveat "not checked against the version of record"
(technical report 174-175) must stay: the journal text was not reached.

Replacement wording:
- Manuscript 216 cell: "Constructed errors (180 invalid patches, R1 manuscript); false refusals measured".
- Technical report 170-171: "All 180 invalid patches were rejected (after one detector fix), including 20 of 20
  stale-source and 20 of 20 protected-scope patches (R1 manuscript Section 3.2 and the deposit's detection report)."

## Summary
| Source | Places | Verdict | Marker |
| --- | --- | --- | --- |
| Laban 2026 | ms 908, 1178; TR 1403 | supported (stronger than the abstract) | remove "abstract"; restore "four models, more degradation with tools" |
| Liu and Tang 2026 | ms 1230 (+ TR 52-60 unmarked) | supported; TR metre/length max holds only for general LLMs | remove; cite Table 3 |
| Rajesh 2026 | ms 910, 1240; TR 1404 | supported; add "audio-language models", "most" | remove |
| SeraEdit R1 | ms 216; TR 171 | supported vs R1 | remove full-text marker; keep version-of-record caveat |

No full text was unavailable. Nothing was committed.
