# Technical report: content merge and readability pass

Research, 2026-12-09 (EST). Follows [rev16-finish-log.md](rev16-finish-log.md) section 4, item 4 (three near repeats
left for a content merge). Edited only `docs/lab/paper/technical-report.md` and this log. Nothing was built, run or
committed. Line numbers are of the report after this pass (LF, 1,844 lines; 1,757 before, the growth is from
re-wrapping and three new bullet lists).

## 1. Rules kept

- No number, claim, evidence label, citation or HTML source comment was changed. Checks after the pass:
  - the set of numeric tokens in the report is identical before and after (no number lost or added);
  - the 8 `<!-- source: ... -->` comments are byte-identical and in the same order;
  - the three empty RC1 slots (TR SLOT 7, 7.1, 7.2) are unchanged;
  - no em dash or en dash in the report.
- No RC1 outcome is stated or predicted.
- Where the two texts of a merged pair differed in a fact, both facts are kept and each is tied to its source. The
  report's text above each source comment comes from the pre-split manuscript's Appendix D (D.1, D.2); the text below
  each comment comes from the pre-split manuscript's Section 2.1 or 2.2 (commit 738e97a45; see
  [rev16-split-map.md](rev16-split-map.md), rows 127-162 and 1397-1460).

## 2. The three merges

| Pair (finish-log lines) | Now at | What was merged | Facts that differed |
|---|---|---|---|
| 1.1, 55 vs 113 ("Code in a music language") | 62-72 | One paragraph. Kept from the D.1 text: StruSpec's pinned official runtime, typed contracts and counterexample-guided repair; Decomposer's frontier and fine-tuned Qwen3 models, headless runtime and forbidden random modifiers; Okuda and Jo's fine-tuned GPT-3 plus ChatGPT; "four models"; 81.03% compiled, 15.98% met every hard constraint; 23.17% vs 18.67% first-attempt success. The 2.1 text's "GPT models" and "a deterministic runtime renders" are folded in. The lower copy (old 113-116) was removed. | None. The 2.1 text was a shorter form of the same facts ("GPT models" covers GPT-3 and ChatGPT). Note: the finish log said "the second adds Decomposer, Okuda and Jo, and 15.98%"; in fact both copies had them. |
| 1.1, 66 vs 118 ("A plan or attributes, executed by another stage") | 74-98 | One paragraph. Kept everything from D.1 (template fields, user revision, melody/bass/motif/chord/drum tracks, randomised engines, listening test with 23 listeners, ByteComposer, MuseCoco and Text2Score details, ComposerX valid for half the prompts, key significantly more often). Added from 2.1: "expand into a multitrack MIDI song" and Text2Score's 83.15% against 55.07% on valid files. The lower copy (old 118-122) was removed. | **Two.** (1) D.1 calls M6(GPT)3 "the closest of the sixteen on the plan side" (and IteraSong the closest on the tool side); 2.1 calls M6(GPT)3 "the closest of the sixteen" with no qualifier. Both kept, each named by source. (2) 2.1 says ByteComposer, MuseCoco and Text2Score hand a plan or attributes "to trained generators"; D.1 says ByteComposer's generator is "GPT-4 writing ABC or a trained TunesFormer-Plus sampler". Both kept, each named by source. |
| 1.2, 139 vs 160 (roles and multiple agents) | 147-160 (with 162-171) | One paragraph at 147. Added from the 2.2 text: the Xing, Plaat and van Stein (2025) citation for CoComposer's comparison; C.-H. Yang et al. (2026: removing role instructions did not lower first-pass accuracy; a withholding reviewer reduced recovery); Sajjadi Mohammadabadi (2026: nine studies, mean difference -0.042). The shared CooperBench sentence (Khatua et al. 2026) appears once. The 2.2 text's Du et al. (2024) and Huang et al. (2024) sentence and its "20 role profiles, of which 9 run" were already in the following paragraph (162-171); its closing "we claim role partitioning only as an organisational device" was added there. The lower copy (old 160-168) was removed. | None. The 2.2 text was a shorter form ("scored above ComposerX on an automatic audio-aesthetics predictor"; "debate trailed self-consistency at equal responses"). |

The second merge also had a paragraph tail that was not a repeat: the "Outside music" text (PAL, Logic-LM 79.9% and
32.6%, grammar-constrained decoding, LLM-Modulo). It now stands as its own paragraph under the 2.1 source comment
(131-137), with a bold "Outside music." label like the other paragraphs of 1.1. The source comment after 1.2 (173)
now has no text below it; the comment itself is unchanged, as required.

Not merged (outside the three listed pairs, still near repeats across the source comments): 1.1 "Notes directly"
(39-60 and 120-129), 1.3 IteraSong/SeraEdit (177-216), 1.4 evaluation (220-241), 1.5 local models (245-257), 1.6
formalisms (261-296). One of these differs in a fact and is left for the next content merge: in 1.4 the D.4 text says
"Neither Libretto nor StruSpec reports invariance, known-groups or gaming tests", the 2.4 text says "None of the
sixteen reports" them.

## 3. Readability pass

Long sentences were split into short ones throughout, semicolon chains were broken up, and parenthetical asides
longer than a clause were made sentences, without changing what is said. The main rewrites:

| Where | Change |
|---|---|
| Line 1 | "research - not for submission" became "research. Not for submission." (spaced hyphen used as a dash). The manuscript's line 1 still has the old form. |
| Status, Numbering (5-18) | Split. Added: "Manuscript limitations are the numbered list in manuscript Section 8.2." |
| 1 intro, 1.1-1.6 | Split; "SeraEdit (Gao 2026) we read" became "We read SeraEdit (Gao 2026)"; MusicConstraintBench family scores restated per family with the same numbers; the SeraEdit §2.2 aside moved to its own sentence; 1.6 split into two paragraphs at "Rule-based and procedural algorithmic composition". |
| T1 caption | "(full; Table 1 in manuscript Section 2 is condensed) (from our novelty matrix ...)" became two sentences. |
| 2.3 (garbled sentence) | "so written constraints hold by design, whenever the engine returns a result, when encoded as hard constraints, at the cost of encoding them by hand" became "Constraints written as hard constraints therefore hold by design whenever the engine returns a result. The cost is encoding them by hand." |
| 2.4 | Split into four paragraphs (redaction; resend and retry; per-call records and replay; capability checks). |
| 2.7, 2.8 | Split; 2.7 into two paragraphs at "A composite score is also reported". |
| 3.1-3.4 | Split; 3.3 into two paragraphs at "These boundaries". "11 of 20 role tool sets" became "Of the 20 role tool sets, 11". |
| 4 intro | Split; see section 4 below for the item-list reference. |
| 5.2, 5.3, 5.4 | Deviations 7, 9 and 17-22 split; 5.3 and 5.4 split. |
| 6 intro | Fragment ("Full X1-X7 result text of ...") made a sentence. |
| 6.1-6.7 | Split. X4 summary ("So X4 shows ...") restated as three refusals and one acceptance. 6.5 "the first draft attributed" kept without a causal "therefore". |
| 6.8 | Opening paragraph and census rule split; same-team repetition made a bullet list. |
| 6.9-6.11 | Split; the audit result now says "The 23 items fall into four groups" (10 + 7 + 4 + 2 = 23, as listed). |
| 9.1.1 | Circularity bullet: the five narrow X6 readings became a nested list. |
| 9.1.3, 9.2 (6, 7, 9), 9.3, 9.5 | Split; the stray blank line inside the 9.2 numbered list (between items 7 and 8) removed. |
| 10 opening (garbled sentence) | "In the first wave, a review panel that was simulated by LLM agents, not people." (no verb) became "The first wave used a review panel simulated by LLM agents, not people." Rest of section 10 split. |
| 11 | Split; the known artifact gaps made a bullet list. |
| 12 intro | Split. |

Also removed one doubled blank line in 1.1 (before "Tool calls").

## 4. Section numbering and cross-references

- **Report headings.** 1 (1.1-1.7), 2 (2.1-2.8), 3 (3.1-3.4), 4, 5 (5.1-5.4), 6 (6.1-6.11), 7 (7.1-7.2), 8, 9 (9.1
  with 9.1.1-9.1.4, 9.2-9.5), 10, 11, 12 (12.1-12.3). No gap, no duplicate; no heading was renumbered.
- **Internal "Section N.M".** Every unprefixed section reference was checked by script against the report's headings
  after the pass: all resolve. One content fix: section 4's intro said audit "item numbers refer to its list in Section
  6.10", but Section 6.10 has no numbered list (it groups the items and points to `paper-code-mismatches.md`). It now
  says "Item numbers refer to the audit's item list, which Section 6.10 describes", and 6.10 says "The numbered item
  list is kept with the round-6 planning documents".
- **Manuscript references.** Every "manuscript Section", "manuscript Sections", "manuscript Table", "manuscript
  limitation" and "manuscript Abstract" reference was checked against the current `manuscript.md` headings (1, 2,
  3.1-3.9, 4.1-4.6, 5.1-5.12, 6.1-6.3, 7.1-7.2, 8.1-8.2, 9, 10.1-10.2, Abstract, Ethical considerations), its
  Tables 1-11 and its limitations 1-18 in Section 8.2: all resolve. Made more precise:
  - "manuscript Section 8, limitation 8" (2.1) became "manuscript Section 8.2, limitation 8";
  - "We have no false-refusal or completion measure (manuscript Section 8)" (1.3) became "(manuscript Section 8.2,
    limitation 5)", the limitation that states it;
  - mixed references that named a manuscript section and then an unprefixed one now say "of this report" for the
    second (9.3 "Not first", section 10 bullets on disclosure, missing literature and production practice);
  - the section 10 ethics bullet now names the manuscript's unnumbered "Ethical considerations" section.

## 5. Left as is (noted, not changed)

- Section 5.2 is headed "Deviations (all 22 entries)", but Section 6.8 cites "deviation 23" (lost X8 source files).
  Both are numbers; neither was changed. The deviations file has grown past the 22 entries this section copies; a later
  pass should either extend 5.2 or say that it lists the first 22.
- The table cells of T1, T2 and T11 and the 12.1 and 12.2 verification notes were left in their original wording
  (metadata and table rows); only their cross-references were checked.
