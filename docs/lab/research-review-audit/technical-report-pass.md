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

## 6. Second pass: 7.2 frame, 5.2 heading, remaining merges, manuscript banner

Research, 2026-12-09 (EST). Edited `docs/lab/paper/technical-report.md` (LF, now 1,859 lines), line 1 of
`docs/lab/paper/manuscript.md` and this log. Read only: `v2/decision-rules.md`, `deviations.md`,
`rc1-fill-fixes.md`, `rev11-fill-sheets.md`, `rev16-split-map.md`. Nothing was built, run or committed. No run folder,
result file, holdout path or private run repository was opened, listed or searched.

### 6.1 Section 7.2 (rc1-fill-fixes.md section 4.1, all five items)

New text above the unchanged slot line `[TR SLOT 7.2, empty: ...]`:

| 4.1 item | What 7.2 now says |
|---|---|
| 1 | **Scope.** 7.2 is the only place for the 17 contrasts' registered outcome categories and historical grades; manuscript 6.1 and slot E point here. Categories are quoted as registered names (`support`, `null`, `contrary`, `not_estimable`, `not_run`). Departures go to `v2/deviation-log.md` (rule D-1). |
| 2 | **Inputs per entry**, as listed in decision-rules section 2: `outcome` (result file), raw p (entry p for E03 and E59), Holm-adjusted p and predicate (R6-242 family table; fill-sheet step 1.7 must match), claim-table status (R6-242), fallback used (M-1), E39 robustness label (M-2), E26 file-level identity (M-3). The claim-table status is in DR section 2 but was missing from the 4.1 list; it is included. |
| 3 | **Members with p = 1.** The 17 in Holm order; not run and not estimable at p = 1 (RL-1), descriptive fallback at p = 1 (M-1). E31 (declared not estimable; O-5 wording if the result file confirms it), E43 and E63 (registered not_run, `holdout_sealed`, OD-R8-1; O-6 wording if the run list confirms it). Never "null", "no effect" or "not distinguished". |
| 4 | **E08 has two parts**: loss count (observed); one-sided exact binomial test of the loss rate against 0.01 (exploratory association; raw p, then Holm-adjusted p, m = 17). |
| 5 | **Verb rules** of manuscript Section 1 and Section 9 item 18: every grade is a historical record of an exploratory run, not a claim; "supports" never used as a claim; the two p phrasings. |

A "Row fields" line lists the columns to fill after the runs. No value, category or grade was entered. The three slot
lines (TR SLOT 7, 7.1, 7.2) are byte-identical.

### 6.2 Section 5.2 heading

`deviations.md` on this branch has 31 numbered entries (1-31). Section 5.2 copies entries 1-22 only, and Section 6.8
cites deviation 23 (lost X8 source files; entry 23 is the X38 corpus regeneration). Heading changed from "Deviations
(all 22 entries)" to "Deviations (entries 1-22 of 31, as of this branch)". The first sentence ("The deviations file
has 22 entries.") was false and became a short paragraph: the section copies the first 22; the file has 31 as of this
branch; entries 23-31 (2026-12-07 and 2026-12-08) concern the regenerated X38 corpus and RC1 entries and are not
copied; Section 6.8 cites deviation 23; entries 32-35 exist on main, not on this branch yet. The rest of 5.2 ("the
other 19 concern experiments", entries 1-22) is unchanged and true of the 22 copied entries. `deviations.md` was not
edited.

### 6.3 Remaining near-repeats merged

Same rule as section 2: the merged text stays above each source comment, the lower copy is removed, and facts that
differ are both kept with their source (pre-split Appendix D.n above, pre-split Section 2.n below).

| Pair | What was merged | Facts that differed |
|---|---|---|
| 1.1 "Notes directly" (D.1 vs 2.1) | The lower paragraph was removed. Added to the upper: CoComposer "has role agents" write ABC (2.1). | **One.** D.1: the Dai et al. pipeline's components and "about 157x the tokens" are not isolated; 2.1: "many more calls". Both kept, with a sentence naming each source. "Llama-3.1-70B" vs "a 70B model" and "LLaMA2-7B" vs "7B model" are the same facts. |
| 1.3 (D.3 vs 2.3) | The lower IteraSong and SeraEdit sentences were removed (all in the upper text: 40 of 40, no locks or stale check, fingerprint refusal, 180 rejected after one fix, 3 of 20, 34 of 110, no false-refusal measure). Its RevGuard sentences and the co-creation paragraph are not repeats and stay below the comment. | None. |
| 1.4 (D.4 vs 2.4) | The lower paragraph was removed. | **One.** D.4: "Neither Libretto nor StruSpec reports" invariance, known-groups or gaming tests; 2.4: "None of the sixteen reports" them. Both kept, each named by source. D.4's "X6 and MG-287 tests" covers 2.4's "X6". |
| 1.5 (D.5 vs 2.5) | The lower paragraph was removed. Added to the upper: the Table T1 pointer (open, local or hosted models) and "manuscript Section 3.4" after "no traffic was captured". | None. |
| 1.6 (D.6 vs 2.6) | One text above the comment, in three paragraphs: works not compared; rule-based composition and the Hadjeres et al. caution; the 2.6 Strasheela, Pachet and Roy, Impro-Visor and Euterpea paragraph; then one closing paragraph ("not new as a typed composition language ... nor is plan-then-realise new"; what remains different; replayable realisation). | Wording only: D.6 "relative to that work and to the sixteen systems above" and 2.6 "among the works read and the sixteen systems of manuscript Table 1" are joined in one sentence. D.6 "We have not yet compared MGL with specific pre-LLM composition languages. That comparison needs a verified reading" and 2.6 "No pre-LLM language was compared experimentally" became "No pre-LLM language was compared with MGL experimentally. Such a comparison needs a verified reading of those works." |

Now no text sits below the source comments of 1.2, 1.4, 1.5 and 1.6; the comments are unchanged. Not merged (outside
the requested scope): in 1.1, "Tool calls and edits" below the 2.1 comment still overlaps "Tool calls" and "Edits"
above it; it also holds the only MusiChat sentence (61 of 64, 36 of 36, 35 listeners).

### 6.4 Manuscript banner

Line 1 of `manuscript.md`, read fresh right before the edit, changed from "**Internal RC1 exploratory research - not
for submission.**" to "**Internal RC1 exploratory research. Not for submission.**", the report's form. Single-line edit
with `sed -b` on line 1 only. After: 1,173 lines, 1,173 CR bytes (CRLF kept), `git diff` shows only line 1. sha256 was
`1d6c306428324c7d95bcbb7f123a4d997174832f5cc299d14f76d5647cb322d7` (matches rc1-fill-fixes.md section 5), now
`f5cb6246540fcf28285d4b8a3183d4ec25f10c94b3472a50b713996ca5966791`. The line has no `r6` marker, HTML comment,
citation key, heading or identifier, so the other manuscript constraints are unaffected.

### 6.5 Checks on the report

- Numeric tokens: the set of distinct numeric tokens is identical before and after. Counts fell only where a repeated
  copy was removed (for example 0.630, 29.37, 1,750, 48.1 once each now), and rose only in the new 5.2 and 7.2 text
  (for example 31, 23, 17, 0.01, the entry numbers 02-63).
- The 8 `<!-- source: ... -->` comments are byte-identical and in the same order.
- The three TR SLOT lines are byte-identical; 7.2 holds no value, category or grade.
- No RC1 outcome is stated or predicted. E31, E43 and E63 statuses are given as pre-run declarations, each to be
  confirmed from the result file or run list.
- No new line over 120 characters outside tables and comments (the ten longer lines are from before this pass). No en
  or em dash in the report.
- sha256 of the report after the pass (LF): `f3fe5fdc9bedbcc33cb758dee838f02e3623c633edbaaf7c4d50d22fc6f3f90e`.
