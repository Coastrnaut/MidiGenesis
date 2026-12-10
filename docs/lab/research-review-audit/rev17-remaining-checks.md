# REV-17 remaining source checks: SCoRe, Tan, Angermeir

Date: 2026-12-09. Closes the three items left open in rev17-leftovers.md ("SCoRe, Tan and Angermeir remain
unchecked") and in rev18-reconciliation.md (REV-17 row). The REV-17 findings are rows 30, 31 and 47 of
rev17-findings.csv. Each says the source has no copy in MG-doc, so the finding and locator were unchecked.
The 2026-12-08 pass applied the "unchecked" sentence (rev17-edits.json, the three `limitations` edits).

## Method

- Citations searched in docs/lab/paper: manuscript.md, novelty-matrix.md, SOURCES.md and
  evidence/literature/C??.json (by name, arXiv id, DOI and OpenAlex id).
- Bibliographic data checked against DataCite (arXiv DOIs 10.48550/arXiv.*), Crossref (the ACM DOI), OpenAlex and
  the arXiv abstract pages. No personal data sent.
- No cached text extract exists in docs/lab/pdf for any of the three. The source register gives no docs/lab/pdf
  file (SOURCES.md:290 hash-not-found, :481 not-cached, :507 hash-not-found); exact candidate names
  (`<id>`, `arxiv-<id>`, `.txt`/`.pdf`) were tested one by one and none exists. Numbers and locators were
  therefore checked against the arXiv HTML full text (2409.12917v2, 2612.00693v1, 2510.25506v3).
- Where the sources are cited: none of the three is cited in manuscript.md or novelty-matrix.md. They appear only
  in the claim JSONs and in the generated SOURCES.md (which `tools/build_sources.py` rebuilds from the JSONs; do
  not edit it by hand).

## 1. SCoRe (Kumar et al., arXiv 2409.12917)

Finding (rev17-findings.csv row 47): absent from MG-doc; 15.8% to 1.4% (also in C06-R2 revised_text) unchecked.

Citations:
- evidence/literature/C06.json:945-972, C06-R2 contrary entry (locator :958, finding, limitations :962).
- evidence/literature/C06.json:452, C06-R2 revised_text: "correct-to-incorrect changes on MATH fell from 15.8%
  to 1.4% of problems (SCoRe, Gemini)".
- evidence/literature/C06.json:1093-1094, redteam_response RP-179 agents-07.
- SOURCES.md:290 and :1036 (generated).

Bibliographic data:
- DataCite 10.48550/arXiv.2409.12917: title matches; 18 authors, first six Kumar, Zhuang, Agarwal, Su,
  Co-Reyes, Singh, as in the entry ("et al."); arXiv v2 (4 Oct 2024).
- OpenAlex W4403885103: published version in ICLR 2025 proceedings (proceedings.iclr.cc). Year 2025 and venue
  "ICLR 2025" are correct. The DOI recorded is the arXiv DataCite DOI; ICLR gives no DOI. Correct.

Numbers and locator (arXiv HTML v2):
- Table 2 (MATH, Gemini 1.5 Flash): base model Delta(t1,t2) -11.2%, Delta c->i 15.8%; SCoRe +4.4%,
  Delta c->i 1.4%. The +15.6 point change is 4.4 - (-11.2). Sec 3 defines Delta c->i as a fraction of problems,
  so "of problems" is right.
- Sec 6.1 text: incorrect answers fixed 14.5% against 9.5% for the base model. The paper's text uses incorrect
  answers as the base here, as the entry says.
- Abstract: +15.6% on MATH and +9.1% on HumanEval; Sec 6 "Models" gives Gemini 1.0 Pro for HumanEval. Matches.
- Locator "Table 2 and Sec 6.1 (MATH); Abstract (HumanEval)" is right.

What the source supports: on MATH with Gemini 1.5 Flash, multi-turn RL training cut correct-to-incorrect
changes from 15.8% to 1.4% of problems. It does not say anything about Claude, Qwen or music. The C06-R2
wording (evidence comes from models not trained to self-correct; not shown for Claude or Qwen) is supported.

Verdict: correct. One fix: the "unchecked" sentence is now stale.

## 2. Tan et al. (arXiv 2612.00693)

Finding (rev17-findings.csv row 30): absent from MG-doc; finding and locator unchecked.

Citations:
- evidence/literature/C11.json:311-322, C11-R1 contrary entry (title :313, locator :314, finding :315,
  bearing :316, limitations :317).
- evidence/literature/C11.json:4, revised_claim: "(two models by two harnesses at matched versions; Tan et al.,
  preprint)".
- evidence/literature/C11.json:326, C11-R1 argument_note: "Tan et al. (preprint, context, not counted) add that
  a model-specific harness advantage is a difference of differences needing two models crossed with two
  harnesses at matched versions."
- evidence/literature/C11.json:1743, redteam response.
- SOURCES.md:507 and :1016 (generated): listed as "Anon ()" with no year, because the entry has no authors, year,
  DOI or arXiv fields; the author list sits inside the title string.

Bibliographic data:
- DataCite 10.48550/arXiv.2612.00693: title "Can Coding-Agent Leaderboards Tell Whether a Harness Advantage Is
  Model-Specific? An Audit of Terminal-Bench and SWE-bench"; authors Yuanyuan Tan, Yingxin Jia, Youwen Zhu,
  Weijia Han, Shijin Wang, Jinming He; 2026; v1.
- OpenAlex W7242029918: same title, year and authors.
- arXiv abstract page: submitted 1 Dec 2026; comment "Agent Evaluation Science Symposium 2026". A preprint.
- SOURCES.md says "DOI not found in OpenAlex". The arXiv DataCite DOI exists and should be recorded.

Numbers and locator (arXiv HTML v1):
- Difference of differences over two models by two harnesses: Sec 3, Eq. 1 (also Sec 1). Correct.
- No clean square in the top 20: under the strictest screen (all four submissions within 30 days, identical
  harness versions) 0 of 17 on Terminal-Bench 2.0 and 0 of 13 on SWE-bench Verified; Sec 4 and Table 1, rules in
  Appendix A. Correct, but the locator names Sec 3 and Table 3 only.
- 28 and 20 runs: Table 3, row "All-fresh minimum, top 20"; Sec 5 says a clean evaluation of the whole
  single-model top 20 needs 28 combinations. The abstract says "at least". These cover every target and
  comparator of the top 20 under one protocol. The entry's "giving every single-model top-20 entry a clean square
  needs 28 ... and 20" is close but not the paper's wording. Reusing submitted scores, 5 added runs
  (Terminal-Bench) and 3 (SWE-bench) give every entry a square, but those squares are not clean (Sec 6).
- 10-30 point harness swings: Sec 1 and Sec 2, cited from other studies, not measured by the authors. The
  limitations field already says so. Correct.
- The bearing (28 and 20 runs cover all top-20 entries, not one contrast) is correct.

What the source supports: a model-specific harness advantage needs a crossed 2x2 design at matched versions, and
public coding-agent leaderboards do not provide one. The C11 revised_claim and argument_note uses are supported.

Verdict: fix needed (bibliographic fields, locator, one finding clause, stale "unchecked" sentence).

## 3. Angermeir et al. (arXiv 2510.25506; ICSE 2026)

Finding (rev17-findings.csv row 31): absent from MG-doc; finding and locator unchecked.

Citations:
- evidence/literature/C11.json:709-733, C11-R2 contrary entry (locator :721, limitations :726).
- evidence/literature/C11.json:4, revised_claim: "reproduction studies find exactly these gaps block
  reproduction (Angermeir et al., context)".
- evidence/literature/C11.json:1756, redteam response.
- SOURCES.md:481 (generated).

Bibliographic data:
- Crossref 10.1145/3744916.3773207: title matches; Proceedings of the 2026 IEEE/ACM 48th International
  Conference on Software Engineering (ICSE '26), published 2026-04-12, pages 1147-1159; nine authors Angermeir,
  Amougou, Kreitz, Bauer, Linhuber, Fucci, Moyon, Mendez, Gorschek.
- DataCite 10.48550/arXiv.2510.25506: same title, v3, relation IsVersionOf 10.1145/3744916.3773207; arXiv year
  2025. The ninth-listed name is Fabiola Moyon C. (DataCite "C., Fabiola Moyon"); the entry's "Moyon C." is an
  acceptable short form.
- Year 2026 and venue "ICSE 2026 (doi:10.1145/3744916.3773207)" are correct.

Numbers and locator (arXiv HTML v3):
- 85 articles studied (abstract, Sec 4); 69 used OpenAI models (Sec 4). Correct.
- 18 seemed to provide complete and executable artefacts: Sec 3.1 (Exclusion of Articles). Correct, but Sec 3.1
  is not in the locator.
- 5 executable, none fully reproduced, 2 partially: abstract and Sec 4.1 summary. Correct.
- Deprecation "in at least four studies": Sec 4.2 text (Table 2 row "Deprecated Models" lists five). Correct.
- 29/85 temperature, 14/85 top-p/top-k, 22/85 context window: Sec 4.2 text. Correct. Table 2 covers the 18
  articles' reproduction factors, not these counts; the locator lists both, which is acceptable.
- Half of the Reusable-badged papers no longer met the badge: Sec 4.3, 8 of 16. Correct. (Sec 4.3 has its own
  count inconsistencies, 11 + 4 vs 16; they do not touch the "half" figure.)

What the source supports: in LLM-centric SE studies, unreported sampling parameters and deprecated models blocked
reproduction, and few studies reported temperature, top-p/top-k or context window. This supports the C11
revised_claim use ("these gaps block reproduction", context only). The OpenAI-only and one-team limits stand.

Verdict: correct on numbers and bibliography. Fix needed: locator gap (Sec 3.1) and the stale "unchecked"
sentence.

## Fixes for the research lead (7)

All in docs/lab/paper/evidence/literature. Line numbers are at the current research/paper head (1386e257b);
another agent is editing the claim JSONs, so match on the old text. Add a wording_log line for each change, as
the 2026-12-08 REV-17 lines do. Then rebuild SOURCES.md with tools/build_sources.py (do not edit it by hand).

### Fix 1. SCoRe limitations, C06.json:962

Old:
`"limitations": "Gemini, MATH and HumanEval only, verified answers, two attempts; not music. No copy in the private archive (MG-doc), so these figures are unchecked there.",`

New:
`"limitations": "Gemini, MATH and HumanEval only, verified answers, two attempts; not music. No copy in the private archive (MG-doc); figures and locator checked against the arXiv v2 text on 2026-12-09 (Table 2, Sec 3, Sec 6.1, abstract; REV-17 remaining checks).",`

### Fix 2. Tan bibliographic fields, C11.json:313

Old:
`"title": "Can Coding-Agent Leaderboards Tell Whether a Harness Advantage Is Model-Specific? An Audit of Terminal-Bench and SWE-bench (Tan, Jia, Zhu, Han, Wang, He; arXiv 2612.00693 preprint)",`

New:
`"title": "Can Coding-Agent Leaderboards Tell Whether a Harness Advantage Is Model-Specific? An Audit of Terminal-Bench and SWE-bench",`
`"authors": "Yuanyuan Tan; Yingxin Jia; Youwen Zhu; Weijia Han; Shijin Wang; Jinming He",`
`"year": 2026,`
`"venue": "arXiv preprint (Agent Evaluation Science Symposium 2026)",`
`"doi": "10.48550/arXiv.2612.00693",`
`"arxiv": "2612.00693",`
`"openalex": "W7242029918",`
`"url": "https://arxiv.org/abs/2612.00693",`

(Same indentation as the title line. Keep work_key `openalex:W7242029918` so no cross-reference breaks. If the
claim-JSON checker rejects any of these keys on a contrary entry, keep the title change and add only authors,
year, doi and arxiv, which the SCoRe and Angermeir entries already use.)

### Fix 3. Tan locator, C11.json:314

Old:
`"locator": "Abstract; Sec 3 and Table 3 (run counts)",`

New:
`"locator": "Abstract; Sec 3, Eq. 1 (definition); Sec 4, Table 1 and Appendix A (no clean square); Sec 5 and Table 3 (run counts); Sec 1-2 (cited 10-30 point swings)",`

### Fix 4. Tan finding, run counts clause, C11.json:315

Old:
`giving every single-model top-20 entry a clean square needs 28 fresh runs on Terminal-Bench and 20 on SWE-bench (Table 3);`

New:
`a clean evaluation of the whole single-model top 20 under one protocol needs at least 28 fresh runs on Terminal-Bench and 20 on SWE-bench Verified (Table 3; reusing submitted scores, 5 and 3 added runs give every entry a square, but not a clean one);`

### Fix 5. Tan limitations, C11.json:317

Old:
`No copy in the private archive (MG-doc), so the finding and locator are unchecked there.",`

New:
`No copy in the private archive (MG-doc); finding and locator checked against the arXiv v1 text on 2026-12-09 (REV-17 remaining checks).",`

(This old text also occurs at C11.json:726. Apply Fix 5 only inside the Tan entry, work_key
openalex:W7242029918.)

### Fix 6. Angermeir locator, C11.json:721

Old:
`"locator": "Abstract; Sec 4.1 RQ1 summary; Sec 4.2 reporting counts and Table 2; Sec 4.3 badges",`

New:
`"locator": "Abstract; Sec 3.1 (18 complete artefacts); Sec 4 (85 and 69); Sec 4.1 RQ1 summary; Sec 4.2 reporting counts and deprecation, Table 2; Sec 4.3 badges",`

### Fix 7. Angermeir limitations, C11.json:726

Old:
`"limitations": "Partial and indirect per verifier: not about capability checks; OpenAI-only; one team's reproduction attempts. No copy in the private archive (MG-doc), so the finding and locator are unchecked there.",`

New:
`"limitations": "Partial and indirect per verifier: not about capability checks; OpenAI-only; one team's reproduction attempts. No copy in the private archive (MG-doc); finding and locator checked against the arXiv v3 text and Crossref (ICSE 2026, pp. 1147-1159) on 2026-12-09 (REV-17 remaining checks).",`

## No change needed

- manuscript.md and novelty-matrix.md cite none of the three.
- C06.json:452 (SCoRe numbers in C06-R2 revised_text), C11.json:4 (Tan and Angermeir in revised_claim) and
  C11.json:326 (Tan in the argument_note) state what the sources support.
- After the fixes, the REV-17 row in rev18-reconciliation.md can drop "SCoRe/Tan/Angermeir unchecked".
