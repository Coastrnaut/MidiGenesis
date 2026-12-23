# Five works that a build fault hid (RP-792, 2026-12-23)

**Answer.** None of the five overturns a reason. One should be cited with changed sentences (Mizrahi). Following up a second (Fekete)
showed that one sentence in the technical report is wrong as written. The other three change no paper sentence.
Three paper changes and one bibliography entry are proposed below; nothing is applied.

**The brief was partly out of date.** Works 1 and 2 were not lost. Since 3 December they stand in `evidence/literature/C11.json` as contrary
entries of C11-R1 and C11-R3, under their DOIs (`10.1162/tacl_a_00681`, `10.52202/075280-1608`) instead of their arXiv numbers, and the
C11 arguments name both. No paper cites either. Works 4 and 5 were screened out because nobody could open them. Work 3 was in no list.

| # | Work | How far read | Bearing on our reason | Disposition |
|---|---|---|---|---|
| 1 | Mizrahi et al. 2024 | main text, pp. 1-11 | limits C11-R1 | cite, two changed sentences |
| 2 | Petrov et al. 2023 | main text to p. 10; not the appendices | limits C11-R3, less than our files say | contrary only |
| 3 | Replies to Tam et al. | two web articles, in full | limits the counterevidence, not the reason | context only |
| 4 | Fekete et al. 2005 | **article not read**; a co-author's note on it, in full | limits C07-R1 for merges only | not cited; one sentence corrected from works we have |
| 5 | Collberg and Proebsting 2016 | **article not read**; parts of the authors' 2013 report | limits C20-R1 | contrary only, not counted |

## 1. Mizrahi et al., several prompts per task (C11-R1)
- **Found** (arXiv v3). On 25 tasks with machine-made rewordings, 10 showed weak agreement between the model rankings of different wordings, 13 medium and 2 strong.
  Wording made a significant difference on 21 of the 25 (Table 4, p. 5). One model ranked first with one wording and ninth with another (p. 5).
  Four OpenAI models were also sensitive, in a small test (Section 7, pp. 9-11).
- **Limits.** 16 open models up to 15 billion parameters, four older OpenAI models, short tasks, no music; 100 samples per wording, so part may be noise.
- **Why cite it.** C11-R1 already admits that a fixed contract is itself a treatment. The papers do not say so. The manuscript names "one
  template per line", but leaves wording out of the list of things the results may not carry over to.

## 2. Petrov et al., unequal token counts (C11-R3)
- **Found.** The factor of 15 compares *languages within one tokenizer* (Shan against English for ChatGPT and GPT-4, Table 1, p. 3). It does not
  compare tokenizers on the same text. For English the nearest figure is Figure 3 (p. 9): a third of the vocabulary makes English about 10%
  longer, a tenth about 30%.
- **Correction for our files.** The reviewer's note in `counterarguments.md` and `redteam-C11.json` say the same text can cost up to 15 times
  more under another tokenizer. The paper does not show that. "Token counts are not comparable across tokenizers" (C11-R3) stays a fair
  inference, but is not a measured result of this paper. The C11 `finding` field is right.
- **Why no change.** I searched both main papers for token counts and found no comparison between models. Costs are given in USD per accepted plan or song.

## 3. Industry replies to Tam et al. (C11-R4, C05-R2); no peer review
- **.txt** (Will Kurt, blog.dottxt.ai, "Say What You Mean"). It reran three tasks on Llama-3-8B with repaired prompts. Structured output was level or better:
  0.78 against 0.77, 0.77 against 0.73, 0.44 against 0.41. It blames prompts that differed between formats. The firm sells structured generation.
- **Dylan Castillo** (dylancastillo.co, 8 December 2024, changed 20 May 2025). He confirmed that result for the same model. On GPT-4o-mini two tasks were level, but
  on Shuffled Objects structured output stayed worse: 95.1 against 89.8 without examples, 92.7 against 65.9 with three (constrained decoding, Table 2).
- **Tam et al. on the same points.** They averaged over nine prompt combinations and themselves name the order of the fields as a cause.
- **Why no change.** Both papers already say that later work found a small effect or a gain; one reply still finds a loss. "Contested" in our files is right.

## 4. Fekete et al., snapshot isolation (C07-R1)
- **Found, second hand.** Dennis Shasha, a co-author, restates Theorem 2.1 with its proof (cs.nyu.edu/~shasha/papers/serializablesnap). If two edits
  start from the same version and only overlapping *writes* are refused, the result can still be one that no one-after-the-other order
  gives. Every such case contains two steps in a row in which an edit read something that a concurrent edit changed.
- **Bearing.** On one branch our check compares the whole version, so any commit in between refuses the edit, and this cannot happen. A
  merge of two branches is the open case, and C07-R1 says so. The manuscript has the musical form of it: on a later build a merge accepted 22 of 24 planted clashes (Section 3.6).
- **Error found on the way.** Technical report Section 3.4 says that commit-time validation "misses write skew" and cites Kung and Robinson.
  Their check compares what was *read* with what others wrote (pp. 218, 221), so it catches this. The check that misses it
  is the write-only one in Berenson et al. Both works are in our archive and bibliography, so Fekete is not needed for the correction.

## 5. Collberg and Proebsting, does the code build (C20-R1)
- **Found.** From the authors' 2013 report (TR 13-03, not peer reviewed; I read the introduction, the build method and Section 4.2). Table 2 sorts 61 build
  errors: missing packages, unavailable environments and failed prerequisites are 13 (21%); missing files 11 (18%); poor documentation 9 (15%); uncategorised 17 (28%).
  The article itself is known to me only through a wiki summary (acawiki.org): 32% built within 30 minutes, 48% with more work.
- **A check by others.** A group at Brown University (cs.brown.edu/~sk/Memos/Examining-Reproducibility) lists 34 systems marked "not building" that did build on re-examination,
  and none the other way. The failure rates are therefore upper bounds.
- **Bearing.** Dependencies are one cause among several, and pinning does not supply missing files or instructions. C20-R1 already claims only "a leading
  cause" and one failure class, from three larger studies. Keep the note in the `gaps` field of `C20.json` that the article was not obtained.

## Paper changes, ready to apply (each OLD is part of one line and occurs once; NEW is one line)
1. `technical-report.md`, Section 3.4 (correction)
   - OLD: `the granularity of what is checked, and it misses write skew (Kung and Robinson 1981; Berenson et al. 1995). Atomic`
   - NEW: `the granularity of what is checked. A check that compares only what two edits wrote misses write skew, where each edit relied on something the other changed (Berenson et al. 1995); a check that also compares what was read catches it (Kung and Robinson 1981). Here a commit to one branch is checked against the whole version, so such a pair is refused, but a merge of two branches can let it through (manuscript Section 3.6). Atomic`
2. `technical-report.md`, end of Section 3.3
   - OLD: `hosted execution interpretable, and this is untested.`
   - NEW: `hosted execution interpretable, and this is untested. One fixed prompt is not neutral either: rewording an instruction changed how models ranked (Mizrahi et al. 2024), so such a comparison needs several wordings.`
3. `manuscript.md`, Section 8.3, item 6
   - OLD: `   effort settings.`
   - NEW: `   effort settings, or for another wording of the same instruction: in a study of 20 models, rewording changed both scores and rankings (Mizrahi et al. 2024).`

**Bibliography entry**, between Melis and Monniaux: `- Moran Mizrahi, Guy Kaplan, Dan Malkin, Rotem Dror, Dafna Shahaf and Gabriel Stanovsky (2024). State of What Art? A Call for Multi-Prompt LLM Evaluation. Transactions of the Association for Computational Linguistics 12:933-949. doi:10.1162/tacl_a_00681; arXiv:2401.00595.`
Licence: CC BY 4.0 for the journal version (Crossref record); the arXiv copy that was read has arXiv's non-exclusive licence (arXiv page).

`mgchart-manuscript.md`: no change. A word search found no sentence that rests on these reasons.

## The other side, for the work I judged least important (Petrov)
Every plan limit is set in tokens. A plan is code, not English prose, so one model's tokenizer may cut it into more pieces than another's, and an equal
limit then gives that model less room. In X8, 37 of 46 failed cells, all Qwen, ended on the output budget or the tool protocol, so part
of that could be a unit effect and not a weakness of the model. **Reply:** nobody measured it, and the English figures suggest tens of percent, not a factor.
In an earlier local run 94.8% of output tokens were reasoning, which is a larger cause. It would matter for any later comparison of models under equal token limits.
Counting the tokens of the 183 recorded plans under both tokenizers would settle it.

## Not read, and where I tried
- **Fekete article:** the author's link on O'Neil's page is dead (404); Shasha's slides refused (403). I fetched a copy from a university course page, saw that it was
  not the authors' or publisher's, read only its first page (abstract) and deleted it. ACM was not tried: it refused automated access to work 5 earlier.
- **Collberg article:** ACM refused on 2 December (search log). The authors' project site refused the start page and the longer report (403); a library page with the abstract blocked us too.
- **Also unread:** Petrov's appendices, the code behind both web articles, most of TR 13-03. Downloads: `C:/GIT/MidiGenesis-tmp/research-r/runs112/`.

## Second reading (research lead, 2026-12-23)
- Read again in the archived copies: Mizrahi et al. report a significant effect of wording on 21 of 25 tasks and a model that ranks first with one wording and ninth with another. Kung and Robinson's program keeps a read set for each transaction, so the correction of Section 3.4 stands.
- All three paper changes are made. In the manuscript I added "most of them small open ones". The sentence about 15 times in `redteam-C11.json` is corrected; the reviewer's own dated note is left as it was written.
- C07-R1 and C20-R1 stay as they are, with two articles that nobody here could open.
