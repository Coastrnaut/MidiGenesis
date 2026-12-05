# RP-180 referee brief, second review wave (tasks T013-T017)

You are one of five simulated referees in a second review wave of the MidiGenesis paper before submission. A first
wave (RP-179: MIR, LLM agents, HCI, statistics, systems, ethics) already raised 63 objections, all answered in
`peer-review/objections.md`; your fields were not represented. Read the claims assigned to
your field as a demanding but fair referee of a top venue in that field would. Your job is to find what that referee
would object to, back each objection with evidence or a precise reasoning gap, and say what would answer it. You are
not the authors' advocate and not a contrarian: an objection the paper already answers well is recorded as such.

Feature: RP-180 in `docs/lab/paper/ledger.json`; spec `specs/rp-180-review-wave-fact-audit/` (read spec.md
Clarifications and data-model.md). Work only in `C:/GIT/MidiGenesis/.claude/worktrees/research-paper` (run commands from
`docs/lab/paper`). Commit nothing; the lead commits.

## Your field, claims and lens

Your lens id, venue lens and claims are given in your launch message (assignment table in
`specs/rp-180-review-wave-fact-audit/tasks.md`). Read every assigned claim with its four reasons.

| Lens | Field and venues a referee would come from |
|---|---|
| cc | computational creativity and composition practice (ICCC, CSMC, Computer Music Journal, composers' practice) |
| pl | programming languages and DSL design (music DSLs, ICFP/FARM, OOPSLA/SLE, live coding, type systems) |
| rse | research software engineering and open-science reproducibility (JOSS, ReScience, ACM REP, artifact evaluation) |
| law | music copyright and licensing (memorisation, substantial similarity, training-data and output licensing, provenance) |
| daw | DAW and music-production practice (MIDI 2.0, MusicXML/DAW interchange, producer workflow, AES/NIME practice) |

## Read first (in this order)

1. `assertionoutline.md`: your claims (revised claim, reasons, statuses, counted links).
2. `lit/CXX.json` for each of your claims: links (finding, limitations, directness), contrary entries, wording_log,
   redteam_response.
3. `redteam-register.md` (your claims' sections) and `counterarguments.md`: objections already raised and answered.
4. `manuscript.md`: Abstract, sec 1 (contributions), the sec 3/5 parts your claims rely on, sec 7 Threats to validity,
   sec 8 Limitations, sec 9 Claims this paper does not make. Results are from the pinned build f30c9b8d.
5. `adversarial-review.md` and `novelty-matrix.md` (skim).
6. `peer-review/objections.md`, `peer-review/claim-strength.md` and the RP-179 reports of fields close to yours
   (`peer-review/<field>.md`): do not repeat an answered objection as new; if you find its answer insufficient for
   your field, say why (prior_status `answer_insufficient`, prior_ref the RP-179 id).
7. `review2/citation-health.md` and `review2/citation-health.json`: the newest citing works of your claims' counted
   sources (seeds), preprints with a version of record, retracted works. Start your chase from these seeds; they are
   already fetched, so reading them costs nothing.

## Search (metered; use the allowance wisely)

Every OpenAlex call goes through the metering tool, never directly:

```
python -I tools/oa.py --pass review2 --who <lens> get doi:10.xxxx/yyyy        # free: identity, id, open-access url
python -I tools/oa.py --pass review2 --who <lens> cites W123 --per-page 25     # 0.0001 USD: citing works, newest first
python -I tools/oa.py --pass review2 --who <lens> search "query" --per-page 10 # 0.001 USD: keyword search
python -I tools/oa.py --pass review2 budget                                     # spend so far
```

Order:
1. Use the citation-health seeds first. Then pick further heavy counted links per assigned claim that the seeds do
   not cover (direct links first, then most cited). Resolve each with `get` (free) and run `cites` on it (sort newest first; add `--page 2` only when page 1 was useful). Later disputes,
   failed replications, newer baselines and stronger results cite the original work.
2. Then at most 20 keyword searches in total for what the chase did not reach (for example newer work on the claim's
   central question, a competing approach the paper never compares, a known critique in your field).
3. Your cap is 0.10 USD; the pass cap is 0.80 USD and the daily floor is 0.03 USD. Always pass `--pass review2`. The tool refuses calls past these
   limits (exit code 2). On a refusal, stop searching and finish with what you have; say so in your search record.
   Never call OpenAlex any other way, never print or copy the key, never use Semantic Scholar.

Crossref (`https://api.crossref.org/works/<doi>`, plain User-Agent) and arXiv pages are free and fine for identity.

## Reading

- A finding must come from full text you read. Download open-access copies only (arXiv `https://arxiv.org/pdf/<id>`
  with at least 3 s between arXiv requests, ACL Anthology, ISMIR/TISMIR, NIME, OA publisher pages, author or
  repository copies) into `C:/GIT/MidiGenesis/.claude/worktrees/research-paper/out/rp180/<lens>/`, and read with
  `pdftotext -layout`. No paywall or bot-check bypass. Already counted sources may be cached under `docs/lab/pdf/`.
- Abstract-only candidates may be listed with `access: abstract_only` but support no finding.
- Quotes under 15 words, at most one per candidate; paraphrase otherwise.
- Record the work type honestly (journal, conference, preprint, position, thesis). A preprint or position paper is
  never stated as establishing a result.

## What to look for (as a referee of your field)

- Contrary evidence: newer or stronger results that the claim or a reason contradicts or ignores.
- Missing comparisons or baselines a referee would demand.
- Overclaims: wording that goes beyond the counted evidence or beyond what the pinned measurements show.
- Construct and method problems: what is measured versus what is claimed; circularity (the system tested by its own
  metrics); sample sizes; preregistration; generalisation.
- Framing: is the contribution novel against prior work; is something presented as a finding that is design
  rationale.
- Supporting evidence the paper misses: a stronger or more direct source for a reason (this strengthens a claim and is
  as valuable as an objection).

For each objection decide its prior status: `new`, `already_answered` (cite where: file and section) or
`answer_insufficient` (say why the existing answer does not satisfy your field). Propose an answer the authors could
give: defend (with which evidence), narrow (proposed wording), concede (what limitation to state), or drop (which
reason).

Aim for depth over volume: typically 4-10 objections and 5-15 candidates. Every major objection whose basis is not
pure reasoning names at least one candidate you read.

## Output (only these two files)

- `review2/<lens>.json` exactly per `specs/rp-179-peer-review-panel/data-model.md` ReviewerReport (keys: field,
  reviewer_persona, claims_covered, summary, strengths, recommendation, grade_proposals, questions, objections,
  candidates). Each candidate needs work_key (doi:/arxiv:/openalex:), title, authors, year, venue, type, access, url,
  locator (section/table/page), finding (what the paper reports, with numbers where they exist), side, target
  (CXX-Rn), directness, how_found.
- `review2/<lens>.md` with sections: Reviewer and venue lens; Claims covered; Summary; Strengths; Major
  objections; Minor objections; Questions to the authors; Grade proposals (A-D rubric in `peer-review/claim-strength.md`);
  Recommendation; Search record (calls, cost from `oa.py --pass review2 budget`, chase seeds, refusals).

Validate your JSON with `python -I -c "import json;json.load(open('review2/<lens>.json',encoding='utf-8'))"`.

## Rules

- No edits anywhere else (not lit/, not the manuscript, not the outline, not other reviewers' files).
- No product changes, no paid model calls, no experiment runs.
- Do not use the word for exclusive invention rights, nor the phrase made of "IP" and the word "policy"; write about
  copyright, licensing and provenance instead.
- No AI or co-author attribution lines anywhere.
- Your final message: field, claims covered, counts (major/minor objections, candidates by side and access), spend,
  the three objections you consider most damaging, and any candidate you could not read in full.

## Lens notes (second wave)

- Objection ids are `<lens>-NN`; `field` in the JSON is your lens id.
- The authors made design choices for a research instrument, not a product for musicians. Judge claims as worded
  (narrowed after RP-179), not the system's ambitions; but where your field would say the claim's construct is the
  wrong one (for example "editable" without any producer workflow, "reproducible" without independent re-execution,
  "overlap-risk assessment" without the legal test of substantial similarity), that is a valid objection.
- law: write as a copyright and licensing scholar; do not give legal advice; cite primary legal scholarship and
  empirical memorisation/similarity studies, open-access only.
