# b17: ScoreSpeak and CSyMR read for C05 (follow-up to b3)

Date: 2026-12-10. Doc-only research agent, research/paper worktree. No edits to existing files; every change below is a
proposal. Sources: arXiv and the Cal Poly repository page, OpenAlex and arXiv search for identity. No Semantic Scholar.
No PDF downloaded or committed (CSyMR was read from the existing cached copy).

## 1. The two works

### 1.1 CSyMR-Bench (read in full)

- Identity: Wang, Vishe, Xu, Novack, Jiang, McAuley, Wu. *CSyMR: Benchmarking Compositional Music Information
  Retrieval in Symbolic Music Reasoning.* arXiv:2601.11556v2 (27 Feb 2026); SIGIR 2026, doi:10.1145/3805712.3809923
  (per C05.json). Read: cached `docs/lab/pdf/arxiv-2601.11556.pdf`, sha256 `dd8d4115...f95aa7`, equal to the
  `cache_sha256` in C05.json. All 5 pages and the appendix read.
- Task: answer multiple-choice questions about a given score (Humdrum kern, converted by OMR). Analysis, not
  generation. One category is "Editing / Rewriting", but it is still a multiple-choice pick (for example, which
  transposed measure is wrong), not an edit made by the model.
- n: 126 items, 41 exam and 85 Reddit items (subset sizes worked out from the Table 2 percentages). Six intent
  categories (Tonal-Harmonic 31, Editing 26, Structural-Textural 23, Effect 16, Composition 16, Genre 14; Fig. 1b).
- Arms (Sec 4.1, Table 1), all on GPT-4.1-mini, temperature 0, one run: zero-shot, few-shot, CoT, CoT few-shot,
  vanilla ReAct without music tools, and ReAct with 16 strictly typed music21 operators (Tooler returns
  natural-language summaries; at most 12 steps for both ReAct arms). Table 2 adds four more models, but only
  zero-shot.
- Outcome (Table 1): accuracy. Music21 ReAct 66.67% (84/126) against vanilla ReAct 61.11% (77/126), CoT few-shot
  61.90%, few-shot 59.52%, CoT 57.94%, zero-shot 50.79%. So +5.6 points over the same loop without tools (7 items)
  and +4.8 over the best no-tool prompt. The tool arm was lower in Genre/Musician (35.71 vs 64.29 for vanilla ReAct,
  5/14 vs 9/14) and Structural-Textural (52.17 vs 56.52), and below few-shot on the exam subset (53.66 vs 56.10).
  The text calls the Genre change "negligible"; the table shows a drop. No interval, no test, no seeds, no token or
  cost figures. One case study (Fig. 4) shows CoT inventing pitches while the tool agent fixes its key assumption.
- Same LLM with and without music tools: **yes**. Vanilla ReAct vs Music21 ReAct isolates the tools on one model.
  Budget matching: only the shared 12-step cap; tokens and cost are not reported.

### 1.2 ScoreSpeak (abstract only; full text not reachable)

- Identity: Nathan S. Lim. *ScoreSpeak: An Agentic System for Natural Language Control of Musical Scores.* MS thesis,
  Computer Science, Cal Poly San Luis Obispo, June 2026; advisor Franz Kurfess.
  <https://digitalcommons.calpoly.edu/theses/3338>; OpenAlex W7165984335 (no DOI, `is_oa` false, no PDF location).
  No arXiv version (arXiv search "ScoreSpeak": 0 results).
- Access: **abstract only.** The repository's full-text link returned HTTP 403 on 2026-12-10, and OpenAlex lists the
  work as closed. The brief asked for a full read; that was not possible. Nothing below goes beyond the abstract.
- Task: editing existing MusicXML scores from natural-language instructions. Not generation of new music; the
  abstract names composition only as future work.
- Design (abstract): an LLM agent with over 80 score-editing tools (notation, instrumentation, articulations,
  dynamics, layout). Benchmark of 752 edit cases, each with an executable reference edit. Metrics: pass rate
  (instruction following), latency and cost.
- Arms: ScoreSpeak configurations against a Cursor CLI coding agent baseline. Best configuration 99.60% pass rate
  vs 75.40% for the baseline.
- Model(s): not named in the abstract. Whether the baseline used the same LLM, and what it could touch (raw MusicXML
  through file and shell tools, presumably), is not stated. Cost and latency figures are not in the abstract. No user
  study mentioned.
- Same LLM with and without music tools: **unknown** from the abstract. It is tools vs a generic coding agent on
  edits, which is the shape of C05-R2 (bounded edits vs whole-file or shell edits), in music.

### 1.3 Does either close part of the gap?

Gap sentence under test: "no study compares full multi-track MIDI songs from the same general LLM with and without a
typed musical tool set at matched budget".

- **CSyMR: no.** It is the same general LLM with and without a typed musical tool set, but the task is
  multiple-choice analysis of given scores, not making songs; there is no MIDI output, no multi-track generation, and
  no budget match beyond a step cap. It does close a weaker gap: "no study compares the same LLM with and without
  musical tools" is false. Any wording that drops "songs" or "generated" must cite CSyMR.
- **ScoreSpeak: no, on the abstract.** It measures edits to existing MusicXML scores against executable references,
  not generated songs, and the abstract does not say the baseline used the same model or a matched budget. It is the
  first music-domain study found that compares a typed musical tool set with a generic coding agent on score edits,
  so it bears on C05-R2's "no music editing study is counted". It cannot be counted until the full text is read.
- The cautious gap wording in b3 holds. Suggested tightened form: "Among the works we read, no study gives the same
  general-purpose LLM a typed musical tool set and compares full multi-track MIDI songs made with and without it at a
  matched budget. The nearest tests are analysis accuracy on given scores (CSyMR: one model, 126 multiple-choice
  items, about 5 points higher with music21 tools, lower in two of six categories) and score edits against a coding
  agent (ScoreSpeak, thesis, abstract only)."

## 2. C05 wording proposals

`docs/lab/paper/assertionoutline.md` is regenerated by `docs/lab/paper/tools/integrate.py` from
`docs/lab/paper/evidence/literature/C05.json`, so every edit goes to the JSON; the outline follows on the next
`integrate.py` run. `docs/lab/paper/SOURCES.md` is built by `docs/lab/paper/tools/build_sources.py` from the same
`C##.json` files (CSyMR already has a row there, line 250: "C05-R1 partial (direct)").

Historical `wording_log` lines (for example the RP-122 line, "diagnoses and edits with musical tools are untested")
are records and stay as written. Each proposal below gets a new wording_log line instead (2.4).

File for all pairs: `docs/lab/paper/evidence/literature/C05.json`.

### P1. `revised_claim` (outline: **Claim (revised)**)

Old:
> Whether musical tools reduce unsupported diagnoses is untested;

New:
> Whether musical tools reduce unsupported diagnoses is untested (one symbolic-score question benchmark found music21 analysis tools raised one model's multiple-choice accuracy by about 5 points, 126 items, one run, lower in two of six categories);

### P2. `reasons[id=C05-R1].note`

Old:
> Narrowed: evidence concerns generic tools; note-level inspection tools are untested.

New:
> Narrowed: counted evidence concerns generic tools; note-level inspection tools were tested once, on multiple-choice questions about given scores (CSyMR, context only), not on diagnoses of songs being revised.

### P3. `reasons[id=C05-R1].argument_note` (outline: C05-R1 *Argument*)

Old:
> none measures unsupported diagnoses of an artifact being revised, and CSyMR stays context.

New:
> none measures unsupported diagnoses of an artifact being revised, and CSyMR stays context: on 126 multiple-choice questions about given scores, GPT-4.1-mini with 16 music21 operators scored 66.67% against 61.11% for the same ReAct loop without them and 61.90% for few-shot CoT (one run, no test), lower in Genre/Musician (35.71 vs 64.29) and Structural-Textural (52.17 vs 56.52); it measures answer accuracy, not unsupported claims.

### P4. `reasons[id=C05-R2].argument_note` (outline: C05-R2 *Argument*)

Old:
> and no music editing study is counted:

New:
> and no music editing study is counted (ScoreSpeak, a thesis read from its abstract only, reports 99.60% of 752 MusicXML edit cases passed with over 80 score-editing tools against 75.40% for a coding-agent baseline, model and budget not stated):

### P5. `reasons[id=C05-R4].argument_note` (outline: C05-R4 *Argument*)

Old:
> and no study of musical tool traces exists.

New:
> and no study of failure attribution from musical tool traces was found (CSyMR shows one music21 trace as a case study only).

### P6. `counterargument` (outline: Counterargument)

Old:
> the endpoint, unsupported revision diagnoses, is measured by no study with musical tools; tools ground facts, not diagnoses.

New:
> the endpoint, unsupported revision diagnoses, is measured by no study with musical tools (the nearest, CSyMR, measures one model's multiple-choice accuracy on given scores with and without music21 tools: 66.67% vs 61.11%, lower in two of six categories); tools ground facts, not diagnoses.

### P7. `gaps` (two sentences)

Old:
> No study of tool grounding for symbolic-score or MIDI diagnoses;

New:
> No study of tool grounding for symbolic-score or MIDI diagnoses (tool grounding for symbolic-score question answering measured once: CSyMR, one model, 126 multiple-choice items; score edits with typed tools against a coding agent reported once: ScoreSpeak, thesis, abstract only);

Old:
> no study of musical tool traces.

New:
> no study of failure attribution from musical tool traces.

Not changed: the outline's R1 "not counted" line for CSyMR (generated from the review verdict, still correct), and
the red-team record `redteam_response.responses[id=RTC-02].finding` (a record of what the red team said).

## 3. Claim-JSON entries (proposal)

### 3.1 CSyMR

CSyMR is already in C05.json as a C05-R1 `links` entry (`doi:10.1145/3805712.3809923`, revision 3, verdict_round3
"partial (context, not countable)"). Its finding and numbers match my full read. No new link is needed. Proposed
change to that entry's `limitations` (append, same field):

Old:
> scores converted by OMR; hallucination shown by one case study.

New:
> scores converted by OMR; hallucination shown by one case study. No token or cost figures; the two ReAct arms share a 12-step cap, so budgets are not matched. Analysis of given scores, not generation; the Editing/Rewriting category is a multiple-choice pick, not an edit by the model. The text calls the Genre change negligible, but Table 1 shows a drop (35.71 vs 64.29).

Proposed `review_response` entry (format of LS-01/LS-02):

```json
{
 "round": "agents-1210b",
 "date": "2026-12-10",
 "id": "AB-01",
 "finding": "CSyMR (doi:10.1145/3805712.3809923, arXiv 2601.11556v2, read in full): the same model (GPT-4.1-mini) with and without 16 typed music21 operators on 126 multiple-choice score questions, 66.67% vs 61.11% for vanilla ReAct, lower in two of six categories; C05 wording that 'no study measures musical tools' is too broad.",
 "answer_type": "b",
 "response": "Accepted in part. CSyMR stays context (review-round3-C05: partial, not countable): it measures answer accuracy on given scores, not unsupported diagnoses or generated songs. The 'untested' and 'no study' sentences now name it as the one music tool-versus-no-tool test found.",
 "action": "revised_claim, C05-R1 note and argument_note, C05-R4 argument_note, counterargument, gaps reworded (b17 P1-P3, P5-P7); CSyMR link limitations extended",
 "evidence": [
  "doi:10.1145/3805712.3809923"
 ]
}
```

### 3.2 ScoreSpeak

New `contrary` entry under `reasons[id=C05-R2]` (format of the lit-sweep 2026-12 contrary entries, such as
arxiv:2610.29060 in C05-R1). It is an abstract-only, never-counted entry. `access` is "abstract", so it cannot become
a counted link until someone reads the full text.

```json
{
 "work_key": "openalex:W7165984335",
 "title": "ScoreSpeak: An Agentic System for Natural Language Control of Musical Scores",
 "authors": "Nathan S. Lim",
 "year": 2026,
 "venue": "Master's thesis, California Polytechnic State University, San Luis Obispo",
 "doi": "",
 "arxiv": "",
 "openalex": "W7165984335",
 "url": "https://digitalcommons.calpoly.edu/theses/3338",
 "version": "submitted version (thesis, June 2026)",
 "access": "abstract",
 "access_note": "Repository abstract page read 2026-12-10; full-text link returned HTTP 403 and OpenAlex lists the work as closed; no PDF downloaded or cached",
 "locator": "Abstract",
 "finding": "An LLM agent with over 80 MusicXML editing tools passed 99.60% of 752 natural-language score-edit cases with executable reference edits in its best configuration, against 75.40% for a Cursor CLI coding-agent baseline; latency and cost were also measured.",
 "entailment": "qualifies: in music, typed score-editing tools beat a generic coding agent on precise edits to existing scores, the musical analogue of C05-R2's bounded edits; the abstract does not say the baseline used the same model or a matched budget.",
 "bearing": "First music-domain tool-versus-generic-agent edit comparison found; supports C05-R2's direction for score edits but is not counted (abstract only, model and budget not stated, one thesis). Edits, not generated songs, so it does not touch the generation gap.",
 "context": "MusicXML scores edited from natural-language prompts; 752-case benchmark with executable reference edits; metrics are pass rate, latency and cost.",
 "limitations": "Master's thesis, not peer reviewed; read from the abstract only; LLM(s) not named; baseline model, tools and budget not stated; cost and latency figures not in the abstract; edits only, no composition; no user study mentioned.",
 "directness": "direct",
 "directness_note": "REV-02 rule: tests the reason's mechanism (typed edit actions vs generic editing) on LLM-driven score editing.",
 "music_domain": true,
 "stance": "mixed",
 "review_status": "unreviewed (agents-1210b b17; contrary entry, abstract only, never counted)",
 "verified": {
  "identity": "Cal Poly Digital Commons theses/3338 (author, title, June 2026, MS Computer Science); OpenAlex W7165984335 (no DOI, closed); arXiv search 'ScoreSpeak' 0 results",
  "hash_match": false,
  "locator_read": "Abstract only",
  "date": "2026-12-10",
  "by": "research agent, agents-1210b b17 (no PDF downloaded or cached)"
 },
 "revision": 4
}
```

Proposed `review_response` entry:

```json
{
 "round": "agents-1210b",
 "date": "2026-12-10",
 "id": "AB-02",
 "finding": "ScoreSpeak (Lim, Cal Poly MS thesis 2026, OpenAlex W7165984335, abstract only): over 80 typed MusicXML editing tools passed 99.60% of 752 edit cases vs 75.40% for a Cursor CLI coding agent; model and budget not stated.",
 "answer_type": "c",
 "response": "Recorded as a C05-R2 contrary entry (direct, mixed, abstract only). It is the first music editing comparison found, so the R2 argument names it next to IteraSong and Fernandes et al.; nothing is counted until the full text is read.",
 "action": "C05-R2 contrary entry; C05-R2 argument_note and gaps reworded (b17 P4, P7)",
 "evidence": [
  "openalex:W7165984335"
 ]
}
```

### 3.3 wording_log lines (append)

```json
"2026-12-10 agents-1210b b17: CSyMR (read in full from the cached v2, hash match) and ScoreSpeak (abstract only) applied to the 'untested'/'no study' sentences: revised_claim, C05-R1 note and argument_note, C05-R2 argument_note, C05-R4 argument_note, counterargument and gaps reworded (old and new text in docs/lab/research-review-audit/agents-1210b/b17-scorespeak-csymr-c05.md); C05-R2 contrary entry openalex:W7165984335 added; CSyMR link limitations extended."
```

## 4. Notes for the research lead

- After the JSON edit, rerun `integrate.py` and `build_sources.py --offline`. ScoreSpeak should get
  `pdf_url_method` none (closed, no DOI). Then check the governance/docs ctest through the build token before asking
  for a merge, because the C05 outline and SOURCES.md are governed outputs.
- The full ScoreSpeak text would settle the open points: which model, whether the baseline used the same model,
  cost per case and how edits were checked. The owner or a person with library access would have to supply it; the
  repository refuses automated fetches.
- CSyMR's 7-item gap on 126 items with no test is weak evidence of a tool benefit in itself. Paper text should give
  the numbers, not "significantly", which the authors use without a test.
